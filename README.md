# ForgePilot

**Open-source-first, VMC-first intelligent CAM platform.**

ForgePilot aims to turn engineering drawings and CAD models into reviewable, machine-aware machining plans using the machine, stock, fixtures, tools and holders actually available on the shop floor.

> **Safety status: research / development software.** ForgePilot does not currently produce certified production-ready NC code. Never run generated or imported code on a machine without qualified review, machine-specific postprocessing, simulation and controlled prove-out.

## Product goal

An operator should be able to:

1. Import a STEP model and its drawing.
2. Confirm material, stock, datums, tolerances and workholding.
3. Register available cutters, holders and machine limits.
4. Review automatically detected machinable features.
5. Generate an explainable operation plan and toolpath proposal.
6. Simulate stock removal and inspect remaining material.
7. Postprocess for the exact machine/controller only after validation.
8. Approve and prove out the program under the shop's procedures.

## Initial scope

The first target is **3-axis VMC milling**. The architecture is intended to expand to 3+2/4-axis, 5-axis, turning and mill-turn after the core workflow is proven.

## Open-source strategy

ForgePilot will integrate rather than rewrite mature capabilities. The initial technical evaluation includes:

- [OpenAutoPath](https://github.com/dialoug/OpenAutoPath) — pinned optional native backend for STEP/XCAF loading, hole geometry, and 3-axis slot/profile recognition; MIT project licence. The bridge is at `native/`; its own documentation explicitly identifies limitations in collision certification and NC production validation.
- [FreeCAD](https://github.com/FreeCAD/FreeCAD) — CAD and Path/CAM ecosystem; verify the exact module and licence obligations before reuse.
- [OpenCAMLib](https://github.com/aewallin/opencamlib) — toolpath algorithms; LGPL-2.1-or-later.
- [Open CASCADE](https://github.com/Open-Cascade-SAS/OCCT) — geometry kernel; review OCCT's LGPL exception and distribution obligations.
- [Clipper2](https://github.com/AngusJohnson/Clipper2) — polygon offsetting; Boost Software License 1.0.

The native bridge fetches OpenAutoPath at immutable commit `778ef2b19cf268fffcd8121e57930c05a3b28331` instead of copying its source into this repository. Its own MIT licence and third-party notices remain applicable. The native option is disabled by default and requires the upstream CAD dependencies; see [native backend instructions](native/README.md).

## Repository layout

```
src/forgepilot/
  domain/       machine, tool, stock and feature models
  safety/       conservative NC static checks (not machine simulation)
tests/
docs/
integrations/   upstream evaluation and integration records
native/         optional C++ STEP, feature-recognition, hole and slot/pocket preview bridge
app/            Qt Quick workspace shell connected to the native STEP recognition API
.github/workflows/
```

## Development quick start

Requires Python 3.11+ for the review-only planner. The native STEP/CAM commands
also require CMake 3.22+, a C++20 compiler, Qt 6.11.1 and OpenCASCADE 7.9.3 as
documented in [native backend instructions](native/README.md).

```bash
python -m venv .venv
source .venv/bin/activate  # Windows: .venv\\Scripts\\activate
python -m pip install -e ".[dev]"
pytest
forgepilot-plan examples/vmc_tool_selection_job.json
```

Build the connected Qt Quick workspace (requires the optional native dependencies):

```bash
cmake -S . -B build -DFORGEPILOT_ENABLE_OPENAUTOPATH=ON -DFORGEPILOT_BUILD_APP=ON
cmake --build build --target forgepilot-app
```

The first workspace milestone imports local STEP/STP files and displays native topology and feature-recognition results. The interactive B-rep viewport, Android document-provider integration, Windows installer and Android APK are not yet implemented. See [app notes](app/README.md).

Optional native CLI build:

```bash
cmake -S . -B build -DFORGEPILOT_ENABLE_OPENAUTOPATH=ON
cmake --build build --target forgepilot-step-recognize forgepilot-holepaths forgepilot-pocketpaths
```

Recognize a STEP model, then use the resulting evidence with an operator-supplied
machine/tool job JSON:

```bash
forgepilot-step-recognize part.step > recognition.json
forgepilot-plan examples/vmc_machine_tool_setup.json --recognition-report recognition.json
```

For registered OpenAutoPath `.oaptl` or compatible FreeCAD `.fctl` tool
libraries, ForgePilot has separate neutral hole and slot/pocket preview commands:

```bash
forgepilot-holepaths part.step tool-library.oaptl holepaths.json
forgepilot-pocketpaths part.step tool-library.oaptl pocketpaths.json
```

The hole workflow resolves setups and registered drills; the slot/pocket
workflow builds regions from recognized face/wire topology, measures their
boundary/depth geometry and plans clearing stages with registered milling tools.
Both produce reviewable path proposals, not controller NC code.

The pinned native CI fixture currently verifies 8/8 hole-segment coverage
(8 operations, 665 moves) and, separately, 2 slot/pocket regions (2 operations,
315 moves and 12 generated tool stages). The hole report distinguishes an
error-free validation from a warning-free validation. The fixture currently
surfaces five generic `missing_plunge` warnings on G73 chip-break drill
operations. The report preserves those raw warnings and separately annotates
them only after verifying the operation's chip-break cycle and first axial feed
from its retract plane; any unmatched warning remains unclassified. These
annotations explain the upstream movement classification, not machine safety,
and the original validation review flag remains set. The pocket fixture reports
successful geometric safety validation, but neither preview has a complete
machine, vise, clamp, holder, spindle or machine-envelope collision certificate.

## Current implementation status

- [x] Initial repository structure and engineering safety policy
- [x] Typed machine, tool, stock and feature domain models
- [x] Conservative NC text preflight checks for a limited documented subset
- [x] Review-only tool candidate selection for confirmed holes, slots, pockets and profiles
- [x] JSON job intake and command-line tool-selection report
- [x] Unit tests and CI workflow
- [x] Optional native STEP/XCAF import and feature-recognition bridge (OpenAutoPath), built and smoke-tested in Linux CI
- [x] Hole geometry handoff to review-only tool candidate selection
- [x] Native neutral hole-toolpath preview CLI wired to the upstream tool library and automatic hole workflow
- [x] Native slot/pocket region-builder and automatic milling-toolpath preview command wired to recognized STEP topology
- [x] Enforce full 8/8 hole-segment coverage in the pinned native STEP CI fixture
- [x] Validate slot/pocket region generation and clearing output on the pinned native STEP fixture
- [ ] Expand hole and slot/pocket preview tests across more independent STEP geometries and tool libraries
- [ ] Calibrated feature confidence and expanded drawing provenance policy
- [ ] Tool/holder collision and reach analysis
- [ ] Setup, fixture and operation planning
- [ ] Verified stock-removal simulation
- [ ] Controller-specific postprocessors and machine prove-out

See [the roadmap](docs/ROADMAP.md), [job input format](docs/INPUT_FORMAT.md), [native backend instructions](native/README.md), [safety model](docs/SAFETY.md), and [upstream evaluation](integrations/UPSTREAMS.md).

## Contribution principle

Every automated decision must be explainable, traceable to input geometry or a shop rule, and reviewable by a qualified manufacturing engineer. Unknown geometry, missing datums, uncertain tool reach, unsupported controller codes or failed validation must stop the workflow rather than silently guess.

## Licence

ForgePilot's original code in this repository is licensed under Apache-2.0. Third-party components retain their own licences and notices. See [LICENSE](LICENSE).


Hole-preview pose conversion is available through `forgepilot-holepath-poses`; see [native backend instructions](native/README.md) for the explicit coordinate and tool-identity contract.
