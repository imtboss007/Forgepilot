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

- [OpenAutoPath](https://github.com/dialoug/OpenAutoPath) — C++20 / Qt / OpenCASCADE CAD-CAM foundation; MIT project licence. Its own documentation explicitly identifies limitations in collision certification and NC production validation.
- [FreeCAD](https://github.com/FreeCAD/FreeCAD) — CAD and Path/CAM ecosystem; verify the exact module and licence obligations before reuse.
- [OpenCAMLib](https://github.com/aewallin/opencamlib) — toolpath algorithms; LGPL-2.1-or-later.
- [Open CASCADE](https://github.com/Open-Cascade-SAS/OCCT) — geometry kernel; review OCCT's LGPL exception and distribution obligations.
- [Clipper2](https://github.com/AngusJohnson/Clipper2) — polygon offsetting; Boost Software License 1.0.

No upstream code is copied into this repository by this initial scaffold. Each dependency must be pinned to a reviewed commit/version, its licence and notices retained, and its build/test status recorded before integration.

## Repository layout

```
src/forgepilot/
  domain/       machine, tool, stock and feature models
  safety/       conservative NC static checks (not machine simulation)
tests/
docs/
integrations/   upstream evaluation and integration records
.github/workflows/
```

## Development quick start

Requires Python 3.11+.

```bash
python -m venv .venv
source .venv/bin/activate  # Windows: .venv\\Scripts\\activate
python -m pip install -e ".[dev]"
pytest
forgepilot-plan examples/vmc_tool_selection_job.json
```

## Current implementation status

- [x] Initial repository structure and engineering safety policy
- [x] Typed machine, tool, stock and feature domain models
- [x] Conservative NC text preflight checks for a limited documented subset
- [x] Review-only tool candidate selection for confirmed holes, slots, pockets and profiles
- [x] JSON job intake and command-line tool-selection report
- [x] Unit tests and CI workflow
- [ ] STEP geometry ingestion through a selected CAD kernel
- [ ] Feature recognition with confidence and provenance
- [ ] Tool/holder collision and reach analysis
- [ ] Setup, fixture and operation planning
- [ ] Verified stock-removal simulation
- [ ] Controller-specific postprocessors and machine prove-out

See [the roadmap](docs/ROADMAP.md), [job input format](docs/INPUT_FORMAT.md), [safety model](docs/SAFETY.md), and [upstream evaluation](integrations/UPSTREAMS.md).

## Contribution principle

Every automated decision must be explainable, traceable to input geometry or a shop rule, and reviewable by a qualified manufacturing engineer. Unknown geometry, missing datums, uncertain tool reach, unsupported controller codes or failed validation must stop the workflow rather than silently guess.

## Licence

ForgePilot's original code in this repository is licensed under Apache-2.0. Third-party components retain their own licences and notices. See [LICENSE](LICENSE).
