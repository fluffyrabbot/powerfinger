#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Create and audit local USD quotes for one P1 population. No purchasing."""
from __future__ import annotations

import argparse
import csv
from datetime import date
from decimal import Decimal
from pathlib import Path
import re
import sys
from urllib.parse import urlsplit

if __package__:
    from .check_p1 import FORMS, P1, population, require, rows, targets
else:
    from check_p1 import FORMS, P1, population, require, rows, targets

FIXED = ("form", "units", "item", "where", "per_device", "required", "target_each_usd")
INPUTS = ("supplier_part", "quote_reference", "quoted_on", "alternate_source",
          "unit_usd", "minimum", "multiple", "stock")
FIELDS = FIXED + INPUTS


def dollars(value, *, positive=False):
    require(bool(re.fullmatch(r"[0-9]{1,8}(?:\.[0-9]{1,8})?", value)),
            f"expected unsigned decimal USD, got {value!r}")
    amount = Decimal(value)
    require(not positive or amount > 0, "missing unit price")
    return amount


def quantity(text):
    require(bool(re.fullmatch(r"[1-9][0-9]{0,8}", text)), f"expected positive units, got {text!r}")
    return int(text)


def template(form, units):
    """Combine the same fitted component across boards before applying MOQ."""
    require(form in FORMS and 1 <= units <= 999999, "invalid build size or form")
    parts = population()
    groups = {}

    def add(item, where, amount, price):
        group = groups.setdefault(item, {"where": [], "count": 0, "price": price})
        require(group["price"] == price, f"mixed cost for {item}")
        group["where"].append(where)
        group["count"] += amount

    for line in rows(P1 / "systems.csv"):
        count = int(line[form])
        if not count:
            continue
        board, price = line["item"], line["target_each_usd"]
        if price != "auto":
            location = "system"
            if board == "Head PCB":
                location = "axis" if form == "pen" else "light"
            add(board, location, count, price)
            continue
        for index in range(count):
            suffix = ("-X", "-Y")[index] if board == "axis" else ""
            if board == "contact" and form == "fixture":
                suffix = ("-local", "-remote")[index]
            for ref, part in parts[board].items():
                value, price = part["value"], part["target_each_usd"]
                if Decimal(price) == 0:
                    # Tails and emitter are in the harness and optic kit. TP is bare PCB.
                    require(ref.startswith(("J", "TP")), f"uncosted {board} {ref}")
                    continue
                if suffix == "-Y" and ref == "U1":
                    require(value == "TMAG5273A2QDBVR", "unexpected X part number")
                    value = "TMAG5273B2QDBVR"
                add(f"{value} / {part['footprint']}", f"{board}{suffix}.{ref}", 1, price)
    result = []
    for item, group in groups.items():
        n = group["count"]
        values = (form, str(units), item, " ".join(group["where"]), str(n),
                  str(n * units), group["price"])
        result.append(dict(zip(FIXED, values)))
    subtotal = sum(Decimal(r["target_each_usd"]) * int(r["per_device"]) for r in result)
    require(subtotal == targets(parts)[form], "quote differs from design target")
    return result


def buy_count(row, minimum, step):
    quantity_needed = max(int(row["required"]), minimum)
    return ((quantity_needed + step - 1) // step) * step


def listing_type(source):
    """The powered parts require the original MPN in both channels."""
    item = source["item"]
    first, second = (urlsplit(source[key]) for key in ("link", "second_link"))
    require(all(source.values()) and first.scheme == second.scheme == "https"
            and first.hostname and second.hostname and first.hostname != second.hostname
            and source["supplier"] != source["second_supplier"]
            and source["catalog_id"] in first.path
            and source["second_mpn"].replace(",", "-") in second.path,
            f"check supplier identifiers for {item}")
    date.fromisoformat(source["checked_utc"])
    if item.endswith((" / R0603", " / C0603", " / C0805")):
        require(source["manufacturer"] != source["second_manufacturer"]
                and source["mpn"] != source["second_mpn"], f"check passive substitute for {item}")
        return "candidate replacement"
    value = item.split(" / ")[0]
    require(source["manufacturer"] == source["second_manufacturer"]
            and source["mpn"] == source["second_mpn"] == (value + ",215" if value == "PESD5V2S2UT" else value),
            f"changed active part for {item}")
    return "same MPN"


def connectors(form, units):
    """Price the separable bench harness. First listed break can exceed batch size."""
    require(form in FORMS and units in (1, 10), "unsupported harness screen")
    branches = 2 if form == "pen" else 1
    counts = {"SYP-02T-1": 1, "SYR-02T": 1, "SYF-001T-P0.6": 2,
              "SMP-04V-BC": branches, "SMR-04V-B": branches, "SHF-001T-0.8BS": 4*branches,
              "SYM-001T-P0.6(N)": 2+4*branches, "FE-ADT-333": branches,
              "FE-ADT-331": 2 if form == "fixture" else branches,
              "A-865": branches, "A-2238": 2 if form == "fixture" else branches}
    for row in rows(P1 / "connectors.csv"):
        n = quantity(row[form])
        part = row["mpn"]
        style = {"A-865": "panel", "A-2238": "panel", "FE-ADT-331": "inline",
                 "FE-ADT-333": "inline"}.get(part, "both")
        require(counts.pop(part, None) == n and row["link"].startswith("https://"),
                f"missing or unexpected termination for {part}")
        require(row["style"] == style, f"unexpected socket option for {part}")
        date.fromisoformat(row["checked_utc"])
        rate = dollars(row["usd_each"], positive=True)
        start = previous = quantity(row["from_pieces"])
        for suffix in ("second", "third", "fourth"):
            threshold, price = row[suffix+"_from"], row[suffix+"_usd"]
            if not threshold and not price:
                continue
            threshold = quantity(threshold)
            require(threshold > previous, f"unordered rate for {part}")
            previous = threshold
            candidate = dollars(price, positive=True)
            if n*units >= threshold:
                start, rate = threshold, candidate
        # Cost at least the displayed break. This is a lower bound on cash
        # because evidence for exact order increments is incomplete.
        pieces = max(start, n*units)
        yield dict(form=form, units=units, style=style, end=row["use"], mpn=part, each_device=n, required=n*units,
                   rate_at_pieces=start, usd_each=rate, fitted_per_unit_usd=rate*n,
                   pieces_for_rate=pieces, batch_at_break_usd=rate*pieces,
                   priced_above_demand="yes" if start > n*units else "no")
    require(not counts, f"missing connector rows {list(counts)}")


def wire_lengths(form):
    """Estimate conductor-mm, including each end and branch. Replace with actual cuts."""
    require(form in FORMS, "unknown harness")
    routes = {}
    for row in rows(P1 / "leads.csv"):
        require(row[form] in {"0", "1", "2"} and row["from"] and row["to"], "bad lead schedule")
        route = row["route"]
        require(route not in routes, f"duplicate lead {route}")
        routes[route] = (quantity(row["cores"])*int(row[form]), quantity(row["example_mm_each"]))
    counts = [sum(n for name, (n, _) in routes.items() if name.startswith(j+" ")) for j in ("J1", "J2", "J3")]
    require(counts == [4, 20 if form == "pen" else 8, {"pen": 9, "fixture": 6}.get(form, 4)],
            f"incomplete lead schedule for {form}")
    return sum(n*length for n, length in routes.values())


def catalog(form, units):
    """Compare the snapshot with design targets. Never turn a listing into a quote."""
    require(units in (1, 10), "catalogue covers only one or ten complete units")
    sources = {}
    for source in rows(P1 / "catalog.csv"):
        item = source["item"]
        require(item not in sources, f"duplicate catalogue line {item}")
        source["second_type"] = listing_type(source)
        sources[item] = source
    details = []
    fitted = cash = unpriced = retail = least_cash = Decimal(0)
    rate = "usd_first" if units == 1 else "usd_at_ten"
    for line in template(form, units):
        item = line["item"]
        detail = dict(line, mpn="", supplier="", catalog_id="", each_usd="", buy="", batch_usd="",
                      target_only_per_unit_usd="", second_type="", second_mpn="", second_supplier="",
                      digikey_each_usd="", lower_cash_mpn="", lower_cash_supplier="", lower_batch_usd="")
        count = int(line["per_device"])
        if item in sources:
            source = sources[item]
            unit = dollars(source[rate], positive=True)
            buying = buy_count(line, quantity(source["minimum"]), quantity(source["multiple"]))
            # All DigiKey rows were sampled as singles or cut tape. The other
            # channel for the radio and Hall sensors is intentionally unpriced.
            prefix = "" if source["supplier"] == "DigiKey" else "second_"
            require(source[prefix+"supplier"] == "DigiKey", f"no retail listing for {item}")
            each = dollars(source[prefix+rate], positive=True)
            single_buy = each * int(line["required"])
            use_second = prefix if single_buy < unit * buying else ""
            cheaper = min(single_buy, unit * buying)
            detail.update(mpn=source["mpn"], supplier=source["supplier"], catalog_id=source["catalog_id"],
                          each_usd=unit, buy=buying, batch_usd=unit * buying,
                          second_type=source["second_type"], second_mpn=source["second_mpn"],
                          second_supplier=source["second_supplier"], digikey_each_usd=each,
                          lower_cash_mpn=source[use_second+"mpn"],
                          lower_cash_supplier=source[use_second+"supplier"], lower_batch_usd=cheaper)
            fitted += count * unit
            cash += buying * unit
            retail += count * each
            least_cash += cheaper
        else:
            amount = count * dollars(line["target_each_usd"], positive=True)
            detail["target_only_per_unit_usd"] = amount
            unpriced += amount
        details.append(detail)
    allowance, = (d["target_only_per_unit_usd"] for d in details
                  if d["item"] in ("Fixture harness", "Replaceable leads and keyed joints"))
    require(isinstance(allowance, Decimal) and allowance > 0, "missing harness allowance")
    connector_lines = list(connectors(form, units))
    def terminations(style, key="fitted_per_unit_usd"):
        return sum(d[key] for d in connector_lines if d["style"] in ("both", style))

    mm = wire_lengths(form)
    # A-7127 is described as 1 ft (30 cm) per $0.06. Use the shorter unit.
    wire = Decimal("0.06")*mm/300
    wire_batch = Decimal("0.06")*((mm*units+299)//300)
    no_harness = fitted+unpriced-allowance
    panel = no_harness + terminations("panel") + wire
    radio, = (d["each_usd"] for d in details if d["mpn"] == "ESP32-C3-MINI-1-N4X")
    reference = panel-radio+Decimal("1.80")
    return dict(form=form, units=units, listed_fitted_per_unit_usd=fitted, listed_batch_usd=cash,
                target_only_per_unit_usd=unpriced, mixed_fitted_per_unit_usd=fitted+unpriced,
                mixed_batch_usd=cash+units*unpriced, digikey_plus_targets_per_unit_usd=retail+unpriced,
                lower_cash_plus_targets_batch_usd=least_cash+units*unpriced,
                harness_target_usd=allowance, j1_j2_usd=terminations("both"), j1_j2_j3_usd=terminations("inline"),
                mixed_with_connectors_before_wire_per_unit_usd=no_harness+terminations("inline"),
                panel_connectors_usd=terminations("panel"), example_conductor_mm=mm, example_wire_usd=wire,
                inline_and_wire_per_unit_usd=no_harness+terminations("inline")+wire, panel_and_wire_per_unit_usd=panel,
                panel_and_wire_batch_usd=(cash+units*(unpriced-allowance)+wire_batch+
                                          terminations("panel", "batch_at_break_usd")),
                panel_and_wire_radio_reference_per_unit_usd=reference), details


def check(quote, form, units):
    """Check one supplier mix at the entered price breaks. No estimates for blanks."""
    required = {r["item"]: r for r in template(form, units)}
    require(tuple(quote.fieldnames or ()) == FIELDS, "quote header differs from template")
    fitted = cash = Decimal(0)
    for row in quote:
        item = row["item"]
        require(item in required, f"duplicate or unexpected line {item}")
        ref = required.pop(item)
        require(None not in row and all(row[k] == ref[k] for k in FIXED),
                f"wrong form, quantity or changed population for {item}")
        require(all((row[k] or "").strip() for k in INPUTS), f"unpriced or unsourced line {item}")
        require(row["alternate_source"].strip().casefold() != row["quote_reference"].strip().casefold(),
                f"alternate repeats the same evidence for {item}")
        require(date.fromisoformat(row["quoted_on"]) <= date.today(), f"future quote date for {item}")
        unit = dollars(row["unit_usd"], positive=True)
        minimum, step, stock = (quantity(row[k]) for k in ("minimum", "multiple", "stock"))
        buying = buy_count(row, minimum, step)
        require(stock >= buying, f"insufficient stock for {item}, need {buying}")
        fitted += unit * int(row["per_device"])
        cash += unit * buying
    require(not required, f"missing quote lines {list(required)}")
    return fitted, cash


def under_cap(form, amount):
    return amount < 10 if form == "ring" else amount <= 25


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("form", choices=FORMS)
    parser.add_argument("--units", type=int, default=1)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--template", type=Path, help="write a new blank CSV without overwriting")
    mode.add_argument("--check", type=Path, help="audit a completed CSV")
    mode.add_argument("--catalog", action="store_true", help="show a partial price screen at one or ten units")
    parser.add_argument("--extras-usd", help="batch freight, taxes, assembly, fees and other non-BOM costs")
    parser.add_argument("--tools-usd", help="reusable programmer, charger, fixture and bench costs")
    args = parser.parse_args(argv)
    try:
        if not args.check:
            require(args.extras_usd is None and args.tools_usd is None, "cost arguments require --check")
        if args.catalog:
            summary, details = catalog(args.form, args.units)
            for key, value in summary.items():
                print(f"{key} = {value}")
            print("Target only:", ", ".join(r["item"] for r in details if not r["mpn"]))
            print("Inline and panel alternatives each replace the harness target. Wire lengths are examples.")
            print("Panel batch includes displayed breaks. Splices, restraints and actual order steps unresolved.")
            print("HOLD. Unconfirmed listings and targets. No stock, shipping, tools or assembly checks.")
            return 0
        if args.template:
            batch = template(args.form, args.units)
            with args.template.open("x", newline="", encoding="utf-8") as stream:
                writer = csv.DictWriter(stream, fieldnames=FIELDS, lineterminator="\n")
                writer.writeheader()
                writer.writerows(batch)
            print(f"Unpriced design target USD {targets(population())[args.form]} per device. HOLD.")
            return 0
        require(args.extras_usd is not None and args.tools_usd is not None,
                "supply --extras-usd and --tools-usd, including explicit zeros")
        extras, tools = dollars(args.extras_usd), dollars(args.tools_usd)
        with args.check.open(newline="", encoding="utf-8-sig") as stream:
            fitted, cash = check(csv.DictReader(stream, strict=True), args.form, args.units)
        print(f"Fitted BOM per device USD {fitted}. Materials including minimums USD {cash}.")
        print(f"Batch extras USD {extras}. Reusable equipment USD {tools}. "
              f"Total outlay USD {cash + extras + tools} for {args.units} device(s).")
        require(under_cap(args.form, fitted), "fitted BOM violates the project ceiling")
        if not under_cap(args.form, (cash + extras) / args.units):
            print("Minimums or extras put delivered cost per device above the parts ceiling.")
        print("BOM arithmetic passes. Review sources, pack, fit and measurements separately. HOLD.")
        return 0
    except (OSError, ValueError, csv.Error) as error:
        print(f"HOLD. {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
