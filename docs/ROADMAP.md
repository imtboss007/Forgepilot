# ForgePilot roadmap

## Phase 0 — engineering foundation
- Establish typed machine, tool, holder, stock and feature models.
- Establish a conservative NC preflight boundary.
- Add tests, CI and explicit safety disclaimers.
- Audit upstream code, dependencies and licence obligations.

## Phase 1 — CAD intake and geometry truth
- STEP import using the selected OpenCASCADE integration.
- Preserve source file identity, units, coordinate systems and model topology.
- Add drawing ingestion for PDF/DXF as a separate evidence source.
- Never infer a missing dimension or datum without marking it unknown.
- Link every recognized feature to source faces/edges and drawing annotations.

## Phase 2 — VMC feature intelligence
- Through/blind holes, counterbores, countersinks, threads.
- Slots, pockets, planar faces, bosses, chamfers and external profiles.
- Confidence scores, competing interpretations and mandatory review states.
- Tolerance/GD&T association where drawing semantics can be reliably parsed.

## Phase 3 — shop-floor digital twin
- Machine travel, spindle, feed, power, torque and controller capabilities.
- Tool + holder assemblies, gauge length, flute reach and collision envelopes.
- Stock, fixtures, clamps, vise, probing and setup datums.
- Versioned machine/tool libraries with provenance.

## Phase 4 — process planning
- [x] First review-only tool candidate selector for confirmed holes, slots, pockets and profiles.
- [x] JSON job input and CLI report for operator-confirmed feature data.
- [ ] Setup and orientation planning.
- [ ] Operation sequencing and rough/semi-finish/finish strategies.
- [ ] Expand tool selection for threads, counterbores, countersinks and chamfers with required geometry metadata.
- [ ] Validate tool/holder reach, gauge length and machine envelope using full assembly geometry.
- Cutting parameter recommendations with source and confidence.
- Human approval of each setup and operation.

## Phase 5 — toolpaths and verification
- Integrate mature CAM algorithms rather than inventing geometry kernels.
- Stock-removal simulation and remaining-stock comparison.
- Cutter, shank, holder, fixture and machine collision analysis.
- Machine-specific postprocessors with regression fixtures.
- Controller dialect tests and NC backplot.

## Phase 6 — production workflow
- Setup sheets, tool lists, estimated cycle time and cost.
- Revision comparison and traceability.
- Controlled prove-out checklist and operator sign-off.
- Feedback capture from measured production results.

## Later expansions
4-axis / 3+2, simultaneous 5-axis, turning, mill-turn, probing automation, pallet systems and shop scheduling.

## Release gates

No phase is production-ready merely because its UI or algorithm works. Each release needs reproducible test data, known limitations, geometry edge-case tests, controller-specific regression tests, and qualified manufacturing review. Machine execution remains a separate controlled process.
