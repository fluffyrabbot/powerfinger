# PowerFinger IP Strategy

## Mission Context

PowerFinger is an accessibility project. Computer input devices are prosthetics
for digital agency. The more redundant ways people have to control things the
way they find most natural, the better as a common good. This project exists to
make that as cheap and accessible as possible.

This IP strategy exists to protect the project's ability to exist, not to
extract rent from it.

---

## License

### Hardware: CERN-OHL-S 2.0 (Strongly Reciprocal)

All hardware designs — schematics, PCB layouts, 3D models, BOM files, assembly
instructions — are licensed under CERN Open Hardware Licence Version 2, Strongly
Reciprocal (CERN-OHL-S 2.0).

This license provides three critical protections:

1. **Reciprocal source disclosure.** Anyone who manufactures or distributes
   products based on these designs must publish their complete modified source.
   This prevents someone from taking the designs, closing them, and selling a
   proprietary version.

2. **Patent retaliation clause.** If any licensee initiates patent litigation
   claiming the covered source or a product constitutes patent infringement,
   all rights granted to them under the license terminate immediately. This
   deters IP plays from anyone within the ecosystem.

3. **Copyleft propagation.** Derivative hardware designs must also be released
   under CERN-OHL-S 2.0. The openness is viral — it cannot be closed.

### Firmware and Software: MIT

All firmware (ESP-IDF code) and companion app code is licensed under MIT. This
is deliberately more permissive than the hardware license because:
- Firmware on its own (without the hardware designs) is not useful for
  competitive closed-source products
- MIT maximizes adoption and contribution from the developer community
- The hardware reciprocity requirement is the load-bearing protection

### Documentation: CC-BY-SA 4.0

All Markdown documentation (`docs/*.md`, READMEs, assembly guides, this file)
is licensed under Creative Commons Attribution-ShareAlike 4.0 International
(CC-BY-SA 4.0). The share-alike posture matches the share-alike posture of
the hardware license. CC-BY-SA is on the OSHWA-approved list of documentation
licenses; CC-BY-NC and CC-BY-ND are not, so we do not use them. See
[`LICENSE-DOCS`](../LICENSE-DOCS) for the full text.

### The Naming Posture

"PowerFinger" — and the variant names "PowerPen" and "PowerPuck" — are used
descriptively. **No trademark is asserted by the maintainers.** This is a
deliberate choice. The reciprocal hardware license, the patent retaliation
clause, OSHWA Certified status (when achieved), and the accessibility-shield
narrative below do the load-bearing protection work. The maintainers have no
plans to file a trademark or operate a custom certification mark. See
[`docs/NAMING-AND-COMPATIBILITY.md`](NAMING-AND-COMPATIBILITY.md) for the
full posture, including the project's response framework if a bad-faith actor
ships a dangerous product under the project name.

### The Conformance Posture

Derivative makers may claim "PowerFinger-compatible" honestly. Published
conformance criteria live in [`docs/CONFORMANCE.md`](CONFORMANCE.md), with
self-attestation as the entire mechanism. There is no certifying body — not
the maintainers, not OSHWA, not anyone else. The conformance categories
(BLE HID profile, hub composition protocol, companion app handshake,
accessibility validation) are defined; the test scripts that vendors run
against the criteria are reserved for future activation when a third-party
productizer is ready to attest. Premature scaffolding of a registry is
explicitly avoided.

### Reference Manufacturer Graph

To remove the "which factory do I even talk to" footgun for downstream
entrants, [`docs/REFERENCE-MANUFACTURERS.md`](REFERENCE-MANUFACTURERS.md)
documents factories and services that have actually run the design at
various volumes (DIY → 25–500 → 500–10k → 10k+). It is a record of public
knowledge with realized COGS, MOQs, lead times, and yield, **not** an
endorsement and **not** evidence of a vendor relationship. The doc has
strict timestamping discipline so stale entries are visually obvious. As
of this writing the doc is a skeleton with a Seeed Studio Fusion+Propagate
placeholder; entries are added as batches actually run.

### Conveyance vs. Internal Modification (CERN-OHL-S 2.0)

A common question from print farms, care facilities, and other internal
production users: do they have to publish their modifications if the
modifications stay inside the organization? **No.** CERN-OHL-S 2.0's
source-disclosure obligation triggers on **conveyance** — distribution
outside the organization (§3.1). A care facility 3D-printing a custom shell
variant for one of its residents and using it internally has not conveyed
anything and has no disclosure obligation. The disclosure obligation
activates only on third-party distribution. This is a built-in feature of
the license. See `docs/NAMING-AND-COMPATIBILITY.md` §6 for the same point in
plain language.

---

## Patent Landscape

### Known Relevant Patents

| Patent | Title | Holder | Year | Threat | Enforcement History |
|--------|-------|--------|------|--------|-------------------|
| US8648805B2 | "Fingertip mouse and base" | Michael P. Bailen / FTM Computer Products | 2014 | **Closest match** — finger-worn optical/trackball/laser device | **Zero litigation in 12 years.** RPX Insight shows 0 cases filed, 0 asserted, 0 as plaintiff. Multiple commercial ring mice ship without enforcement. |
| US20130063355A1 | "Mouse with a finger triggered sensor" | Individual inventor | 2013 | Finger-mounted optical sensor for cursor | No known enforcement |
| US20150241976A1 | "Wearable finger ring input device" | Individual inventor | 2015 | Ring housing, motion sensor, BLE | No known enforcement |
| US8125448B2 | "Wearable computer pointing device" | Individual inventor | 2012 | U-shaped finger device with optical sensors | No known enforcement |
| CN102023731A | "Wireless tiny finger-ring mouse" | Chinese filing | 2010 | Ring-form mouse for mobile terminals | No known enforcement |
| Apple (2025) | Trackball Apple Pencil | Apple Inc. | 2025 | Ball-tip pen with optical sensors, any-surface | Apple does not sue open-source hardware makers or small peripheral companies. Their enforcement targets large direct competitors (Samsung, Masimo, Qualcomm). |
| Prolo "Modtouch" | Capacitive touch + IMU ring | Prolo Team | 2025 | Specific to dual-zone thumb trackpad | Different mechanism entirely |

### Wand-Specific Patents

The wand's patent position is cleaner than the ring's. Detailed analysis in
[WAND-COMPETITIVE.md](WAND-COMPETITIVE.md).

| Patent | Title | Holder | Year | Threat | Analysis |
|--------|-------|--------|------|--------|----------|
| US12,353,649 | "Input device with optical sensors" | Apple | 2025 | **Low** | Claims require optical sensors (optical flow, laser speckle). Wand uses Hall effect + magnetic ball — different physics. Apple enforces against billion-dollar competitors, not open-source. |
| US5210405A | "Pen-type input device with ball" | Matsushita | 1991 | **None (expired 2005)** | Ball-in-pen-tip with rotation sensors. Strong prior art establishing the core concept as unpatentable since 1991. |
| US6633282B1 | "Ballpoint pen type input device" | Monroe/Rondevoo | 1999 | **None (expired 2019)** | Wireless ball pen pointing device. Prior art for wireless ball-pen concept. |
| US20010025289A1 | "Wireless pen input device" | Xybernaut | 2001 | **None (abandoned)** | Bluetooth roller-ball pen on any flat surface. Abandoned — no patent protection, but strong prior art. |

**Wacom (2,000+ patents):** All cover pen-to-digitizer coupling (EMR/AES).
A BLE HID pen with a ball sensor touches none of it. Wacom's 2024 enforcement
(vs Maxeye) targeted a USI-compliant digitizer stylus, confirming their scope.

**Microsoft Surface Pen patents:** Cover digitizer protocol features. Not
applicable to a standalone BLE HID pointing device.

**SwiftPoint (WO2006080858A1):** Claims cover a sliding-base pen-grip mouse form
factor. Different device class from a pen-tube with ball at tip.

### Assessment

**Ring:** The general concept of "ring + sensor = mouse" is broadly patented. The
specific combination in PowerFinger (middle fingertip pad, drag-to-track, angled
sensor mount, direct optical or mechanical ball) may or may not fall within
existing claims. No patent holder in this space has ever enforced against any
ring mouse product — commercial or open source. FTM Computer Products has zero
litigation in 12 years despite Padrone, Prolo, AirKLC, and Magnima all shipping
products in this space.

**Wand:** The patent position is cleaner than the ring's. The ball-in-pen-tip
concept has expired prior art dating to 1991. The major patent portfolios in the
stylus space (Wacom, Apple Pencil, Microsoft Surface Pen) all cover
digitizer-coupled devices — a BLE HID pen with Hall effect ball sensing uses
none of these technologies. Apple's trackball pencil patent (US12,353,649,
granted July 2025) is the only active patent worth monitoring, and its claims are
tied to optical sensing, not Hall effect.

**A freedom-to-operate (FTO) opinion from a patent attorney is required before
Phase 2 investment.** Estimated cost: $2–5K. This is gated at Phase 1.5 in the
execution plan. The FTO should specifically analyze:
- US8648805B2 (FTM fingertip mouse) against the ring design
- US12,353,649 (Apple trackball pencil) system-level claims against the wand
  design, confirming the Hall-effect vs optical distinction provides clearance

---

## Defensive Publication Strategy

Every hardware design committed to this repository constitutes a **defensive
publication** — a dated, public, enabling disclosure that creates prior art.

### Why This Matters

A defensive publication prevents anyone from obtaining a patent on the published
design *after* the publication date. It does not invalidate existing patents, but
it blocks future patent applications covering the same ground.

### Requirements for Effective Defensive Publication

For prior art to be maximally useful, it must be:

1. **Enabling.** Someone skilled in the art must be able to build the device from
   the description. Complete schematics, BOM, assembly instructions, and firmware
   source satisfy this requirement.

2. **Publicly accessible.** The repository must be public. Git commit timestamps
   provide verifiable dates.

3. **Searchable by patent examiners.** USPTO examiners search Google Patents,
   Google Scholar, IEEE, and major technical publication databases. A Hackaday.io
   project page or arXiv preprint is more discoverable than a GitHub repo alone.

4. **Specific.** Each publication should describe the exact sensing mechanism,
   form factor, angle, interaction model, and intended use case.

### Publication Checklist

When committing a new design variant:

- [ ] Complete schematic (KiCad or equivalent)
- [ ] Bill of materials with specific part numbers
- [ ] 3D model files (STEP/STL) for all mechanical parts
- [ ] Assembly instructions with photos/diagrams
- [ ] Firmware source code
- [ ] Design rationale explaining *why* this combination of choices
- [ ] Commit message includes: form factor, angle, sensing mechanism, optional
      capabilities, BOM estimate, intended use case (pointing/OCR/accessibility)

### External Publication

In addition to the GitHub repository, publish to at least one of:

- [ ] Hackaday.io project page (high visibility in hardware community)
- [ ] arXiv preprint (indexed by patent offices)
- [ ] OSHWA certification (Open Source Hardware Association)
- [ ] Instructables / WikiHow build guide (broad public reach)

---

## Defensive Alliances

### Open Invention Network (OIN)

OIN provides royalty-free cross-licenses for Linux-related patents among its
members. If PowerFinger's firmware runs on Linux (ESP-IDF is FreeRTOS-based,
not Linux), OIN may not directly apply. However, the companion app (if Linux-
based) could qualify. Evaluate membership when the project has community
traction.

### Unified Patents / Linux Foundation

The Linux Foundation and CNCF partner with Unified Patents for:
- NPE (non-practicing entity) risk analysis
- Patent portfolio analysis
- PATROLL prior art bounty program

Membership is available to open-source projects. Consider when/if a patent
threat materializes.

### EFF (Electronic Frontier Foundation)

The EFF maintains resources for patent troll victims and has directly intervened
in cases involving open-source projects (GNOME vs. Rothschild Patent Imaging).
Contact proactively if threatened.

---

## The Accessibility Shield

PowerFinger's strongest defense is not legal — it's narrative.

This project exists to make computer input accessible to people with limited
mobility. The base ring targets up to $15 in fitted prototype parts. The
designs are open so others can build, adapt and repair them.

No patent holder has ever survived public scrutiny for suing an open-source
accessibility project. The GNOME case (2019) demonstrated that community
mobilization + institutional support + strong narrative can destroy a patent
outright.

If threatened:
1. Publish the threat publicly with full context
2. Frame accurately: "Patent holder sues open-source accessibility project
   developing low-cost pointing devices for people with disabilities"
3. Engage EFF and open-source advocacy organizations
4. Rally the community for prior art searches via PATROLL
5. If the patent is weak, file for inter partes review (IPR) at USPTO

The cost of this defense strategy is near-zero until activated. The deterrent
value is high.

---

## Action Items

| Action | When | Cost | Status |
|--------|------|------|--------|
| Publish repo under CERN-OHL-S 2.0 + MIT | Now | $0 | Done |
| Declare documentation license (CC-BY-SA 4.0, `LICENSE-DOCS`) | Now | $0 | Done — see scope at `docs/scoping/LICENSE-REVISION-SCOPE.md` |
| Publish naming-and-compatibility posture (`docs/NAMING-AND-COMPATIBILITY.md`) | Now | $0 | Done |
| Commit detailed design files for P0 variant | Phase 1 | $0 | Pending — schematics + routed PCB outstanding |
| Publish Hackaday.io project page | Phase 1 | $0 | Pending — content ready, see `docs/DEFENSIVE-PUBLICATION.md` §1 |
| FTO opinion from patent attorney | Phase 1.5 | $2–5K | Blocked by funding |
| OSHWA certification (per variant: ring → hub → pen → puck) | Phase 2 | $0 (self-cert) | Blocked on routed PCB + complete BOM. Working hardware NOT required (FAQ explicit). |
| OSHWA Open Healthware Certification (announced 2026-01-09) | Parking lot | $0 | Revisit after standard cert lands and program matures past wireframe |
| Evaluate OIN/Unified Patents membership | Phase 2+ | $0 | Pending |
