#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""C2 material screen and blank quote forms. No live prices or ordering."""
from __future__ import annotations

import argparse
import csv
from datetime import date
from decimal import Decimal, ROUND_UP
from pathlib import Path
import sys

if __package__:
    from . import check_compact as design, p1_quote as quotes
    from .check_p1 import BOM_LIMITS, P1, require, rows, under_cap
else:
    import check_compact as design
    import p1_quote as quotes
    from check_p1 import BOM_LIMITS, P1, require, rows, under_cap

OPTIC = "PAT9125EL-TKIT / PAT9125EL"
PACK = "Protected pack"
COMMON = {PACK, OPTIC, "Hard parts", "Primary", "Presence",
          "Glides", "Harness", "Retention"}
OPTIONS = {"ring": {"Band and liner"}, "pen": {"Split grip"}, "puck": set()}
LANDS = {"J2": "Click", "J3": {"Link", "Arc"}, "J4": "SWD", "SW1": "Travel"}
BOARD_RATE = "https://docs.oshpark.com/services/two-layer-hhdc/"
BOARD_PRICE_DATE = "2026-12-21"


def board_rate(board):
    """USD 5 per square inch for three copies. Screen bounding boxes, including the disc.
    Round up a lot to cents, then a fitted copy to four decimals. No actual quote.
    """
    if board == "tip":
        width = height = Decimal("9")
    else:
        width, height = (Decimal(str(max(t))) - Decimal(str(min(t)))
                         for t in zip(*design.OUTLINES[board]))
    require(min(width, height) >= Decimal("6.35"), "check minimum board dimensions")
    triple = (5*width*height/Decimal("25.4")**2).quantize(Decimal(".01"), rounding=ROUND_UP)
    each = (triple/3).quantize(Decimal(".0001"), rounding=ROUND_UP)
    return each, triple


def entries(path):
    result = {}
    for row in rows(path):
        key = row["item"]
        require(key and key not in result and None not in row and None not in row.values(),
                f"duplicate or malformed {key} in {path}")
        result[key] = row
    return result


def fitted_parts(form):
    location = {}
    population = design.population()
    for board in design.ASSEMBLY[form]:
        for ref, part in population[board].items():
            if part["item"] == "land":
                expected = LANDS.get(ref)
                actual = part["footprint"]
                require(actual in expected if isinstance(expected, set) else actual == expected,
                        f"uncosted {board}.{ref}")
                continue
            key = f"{part['value']} / {part['footprint']}"
            location.setdefault(key, []).append(f"{board}.{ref}")
    require(location.get(OPTIC) == ["puck.U5" if form == "puck" else "tip.U5"],
            "optical population mismatch")
    return location


def single_options(details):
    choices = [dict(second_type="same MPN", mpn=row["mpn"], supplier=row["scope"],
                    each_usd=Decimal(row["target_each_usd"]), per_device=row["per_device"],
                    required=row["required"], batch_usd=row["listed_batch_usd"],
                    digikey_each_usd=row["single_each_usd"]) for row in details if row["single_source"]]
    return quotes.single_options(choices, [])


def screen(form, units):
    """Count each fitted ref, including a split head, before applying lot minimums."""
    require(form in OPTIONS and units in (1, 10), "expected one or ten C2 devices")
    materials = entries(design.BASE / "materials.csv")
    active = {k: v for k, v in materials.items() if v[form]}
    require(set(active) == COMMON | OPTIONS[form], f"incomplete fitted materials for {form}")
    # Reuse previously checked prices only for exactly matching electrical parts.
    shared = entries(P1 / "catalog.csv")
    local = entries(design.BASE / "catalog.csv")
    parts = fitted_parts(form)
    require(set(local).isdisjoint(shared) and set(local) <= parts.keys(),
            "ambiguous or unpopulated listing")
    sources = {**shared, **local}
    for item in active:
        if item != OPTIC:
            require(item not in parts and active[item]["scope"], f"missing scope or duplicate {item}")
            parts[item] = [form]
    boards = {"Point board" if b == "tip" else "Body board": b for b in design.ASSEMBLY[form]}
    for item, board in boards.items():
        parts[item] = [board]
    rate = "usd_first" if units == 1 else "usd_at_ten"
    listed = cash = allowances = fitted_board = board_cash = Decimal(0)
    details = []
    for item, refs in parts.items():
        n = len(refs)
        line = dict(form=form, units=str(units), item=item, where=" ".join(refs),
                    per_device=str(n), required=str(n * units))
        if item in boards:
            board = boards[item]
            amount, lot = board_rate(board)
            lots = (units+2)//3
            fitted_board += amount
            board_cash += lots*lot
            detail = dict(basis="published area rate", scope="OSH Park 0.8 mm ENIG 2 oz, confirm fit",
                          mpn=f"C2 {board}", checked_utc=BOARD_PRICE_DATE, source=BOARD_RATE,
                          pieces_for_rate=3*lots, listed_batch_usd=lots*lot, single_source="",
                          single_each_usd="")
        elif item in active:
            amount = quotes.dollars(active[item][form], positive=True)
            allowances += amount
            detail = dict(basis="allowance", scope=active[item]["scope"], mpn="", checked_utc="",
                          source="", pieces_for_rate="", listed_batch_usd="",
                          single_source="", single_each_usd="")
        else:
            require(item in sources, f"missing listing for {item}")
            source = sources[item]
            require(source["link"].startswith("https://") and source["mpn"],
                    f"missing source for {item}")
            date.fromisoformat(source["checked_utc"])
            amount = quotes.dollars(source[rate], positive=True)
            purchase = quotes.buy_count(line, quotes.quantity(source["minimum"]),
                                        quotes.quantity(source["multiple"]))
            listed += n * amount
            cash += purchase * amount
            # Only compare prices for identical manufacturer parts. Most of the
            # second listings for passives are potential substitutes instead.
            single = source["second_link"]
            if item in shared and quotes.listing_type(source) != "same MPN":
                single = ""
            if single:
                key = source["mpn"].split("(")[0].replace(",", "-")
                require(key in single and "www.digikey.com/" in single,
                        f"alternate listing mismatch for {item}")
                second = quotes.dollars(source["second_" + rate], positive=True)
            detail = dict(basis="listing", scope=source["supplier"], mpn=source["mpn"],
                          checked_utc=source["checked_utc"], source=source["link"],
                          pieces_for_rate=purchase, listed_batch_usd=purchase * amount,
                          single_source=single, single_each_usd=second if single else "")
        details.append(dict(**line, target_each_usd=str(amount), fitted_usd=n * amount, **detail))
    total = listed + fitted_board + allowances
    cap = BOM_LIMITS[form]
    pair = sum(Decimal(active[item][form]) for item in (PACK, OPTIC))
    options = single_options(details)
    change, saved, moved = max((o for o in options if under_cap(form, total+o[0])),
                               key=lambda o: o[1], default=(Decimal(0), Decimal(0), ""))
    summary = dict(form=form, units=units, status="HOLD", fitted_limit_usd=cap,
                   listed_per_unit_usd=listed, listed_batch_usd=cash,
                   board_per_unit_usd=fitted_board, board_batch_usd=board_cash,
                   allowance_per_unit_usd=allowances,
                   mixed_per_unit_usd=total, margin_usd=cap-total, pack_plus_optic_max_usd=cap-total+pair,
                   mixed_batch_usd=cash+board_cash+units*allowances,
                   shift_to_singles=moved, alternate_per_unit_usd=total+change,
                   alternate_batch_usd=cash+board_cash+units*allowances-saved)
    return summary, details


def template(form, units):
    _, details = screen(form, units)
    return [{k: row[k] for k in quotes.FIXED} for row in details]


def family():
    """One of each. Share purchase multiples, never offset one device's cap against another."""
    sources = {**entries(P1 / "catalog.csv"), **entries(design.BASE / "catalog.csv")}
    grouped = {}
    for form in design.FORMS:
        totals, details = screen(form, 1)
        require(under_cap(form, totals["mixed_per_unit_usd"]), f"over target for {form}")
        for row in details:
            item, basis = row["item"], row["basis"]
            if basis == "published area rate":
                key = row["mpn"]  # one common tip drawing, three different bodies
            elif basis == "allowance":
                key = form + " " + item  # no presumed break or minimum
            else:
                key = item
            line = grouped.setdefault(key, dict(item=key, basis=basis, source=row["source"],
                                               mpn=row["mpn"], usd_each=row["target_each_usd"],
                                               required=0, forms="", fitted_usd=Decimal(0)))
            require(line["usd_each"] == row["target_each_usd"] and line["mpn"] == row["mpn"],
                    f"ambiguous family price for {key}")
            line["required"] += int(row["required"])
            line["forms"] = (line["forms"]+" "+form).strip()
            line["fitted_usd"] += row["fitted_usd"]
    for item, line in grouped.items():
        n = line["required"]
        if line["basis"] == "listing":
            src = sources[item]
            units = quotes.buy_count(line, quotes.quantity(src["minimum"]), quotes.quantity(src["multiple"]))
            amount = Decimal(line["usd_each"]) * units
        elif line["basis"] == "published area rate":
            lots = (n+2)//3
            units, amount = lots*3, lots*board_rate(item.split()[1])[1]
        else:
            units, amount = n, line["fitted_usd"]
        line.update(modeled_pieces=units, modeled_surplus=units-n, modeled_usd=amount)
    return list(grouped.values())


def audit(quote, form, units):
    fitted, cash = quotes.check_lines(quote, template(form, units))
    require(under_cap(form, fitted), f"{form} fitted USD {fitted} exceeds {BOM_LIMITS[form]}")
    return fitted, cash


def write(path, data, fields=None):
    with path.open("x", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields or list(data[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(data)


def export(out):
    """Create a fresh directory. Never refresh in place over an operator's work."""
    summary, details = [], []
    if out:
        out.mkdir(parents=True, exist_ok=False)
    for form in design.FORMS:
        for units in (1, 10):
            totals, lines = screen(form, units)
            summary.append(totals)
            details.extend(lines)
            if out:
                write(out / f"{form}-{units}.csv", template(form, units), quotes.FIELDS)
            print(f"{form} x{units} USD {totals['mixed_per_unit_usd']} provisional per device, "
                  f"{totals['margin_usd']} remaining. "
                  f"Parts with listings plus board lots USD "
                  f"{totals['listed_batch_usd']+totals['board_batch_usd']}.")
    combined = family()
    print(f"One of each including lots, USD {sum(t['modeled_usd'] for t in combined)} "
          "before fees, work, equipment and delivery. Assumes single sets of the unpriced items.")
    if out:
        write(out / "screen.csv", summary)
        write(out / "breakdown.csv", details)
        write(out / "one-of-each.csv", combined)
    print("HOLD. Public listings, board area rates and allowances. Stock and minimums require review.")
    for row in summary:
        require(under_cap(row["form"], row["mixed_per_unit_usd"]), f"over target for {row['form']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--output", type=Path, help="write blank quote CSVs in a new directory")
    mode.add_argument("--check", type=Path, help="audit a completed CSV against its population")
    parser.add_argument("--form", choices=design.FORMS)
    parser.add_argument("--units", type=int, choices=(1, 10))
    parser.add_argument("--extras-usd", help="batch delivery, assembly, fees, taxes and other costs")
    parser.add_argument("--tools-usd", help="reusable bench and charging equipment")
    args = parser.parse_args()
    try:
        extras = (args.form, args.units, args.extras_usd, args.tools_usd)
        if not args.check:
            require(all(x is None for x in extras), "form, units and extras require --check")
            export(args.output)
            return 0
        require(all(x is not None for x in extras),
                "supply form, units, extras-usd and tools-usd including explicit zeros")
        with args.check.open(newline="", encoding="utf-8-sig") as source:
            fitted, cash = audit(csv.DictReader(source, strict=True), args.form, args.units)
        total = cash + quotes.dollars(args.extras_usd) + quotes.dollars(args.tools_usd)
        print(f"Fitted USD {fitted} each, batch materials USD {cash}, total outlay USD {total}.")
        print("HOLD. Arithmetic only. Check identities, evidence, geometry and safety independently.")
        return 0
    except (KeyError, OSError, ValueError, csv.Error) as error:
        print(f"HOLD. {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
