# ForgePilot roadmap

## Application foundation — first connected workspace

- [x] Add a Qt Quick application target behind the optional native build flag.
- [x] Connect local STEP/STP intake to the existing OpenCASCADE import and feature-recognition API.
- [x] Run STEP analysis on a worker thread and surface topology / feature counts.
- [ ] Add interactive B-rep rendering, selection and camera controls.
- [ ] Add Windows packaging and dependency deployment.
- [ ] Add Android packaging, document-provider access and a verified native OCCT build.
- [ ] Connect machine setup, tools, operations and verification screens to their domain services.

The current application target is an initial connected workspace, not a completed desktop or mobile product.

## Phase 0 — engineering foundation
- Establish typed machine, tool, holder, stock and feature models.
- Establish a conservative NC preflight boundary.
- Add tests, CI and explicit safety disclaimers.
- Audit upstream code, dependencies and licence obligations.

## Phase 1 — CAD intake and geometry truth
- [x] STEP import using the pinned OpenAutoPath/OpenCASCADE integration.
- [x] Preserve STEP unit count, face identity and recognized hole geometry/three-axis topology in a machine-readable report.
- [x] Run import and three-axis recognition regression on two independent upstream STEP models (second model is not yet a second CAM toolpath fixture).
- [ ] Drawing ingestion for PDF/DXF as a separate evidence source.
- [ ] Preserve drawing-to-CAD coordinate/datum alignment and annotation provenance.
- [ ] Preserve full source file identity, units, coordinate systems and model topology across all supported CAD formats.
- [ ] Never infer a missing dimension or datum without marking it unknown.
- Link every recognized feature to source faces/edges and drawing annotations.

## Phase 2 — VMC feature intelligence
- Through/blind holes, counterbores, countersinks, threads.
- Slots, pockets, planar faces, bosses, chamfers and external profiles.
- Confidence scores, competing interpretations and mandatory review states.
- Tolerance/GD&T association where drawing semantics can be reliably parsed.

## Phase 3 — shop-floor digital twin
- [x] Typed work-coordinate transform, stock placement and fixture/clamp keep-out envelope models.
- [x] Initial machine-travel and conservative AABB overlap checks with an explicit non-certificate boundary.
- [x] Static STEP B-rep solid comparison for stock/fixture and fixture/fixture pairs, with common-volume and minimum-distance checks.
- [ ] Machine travel, spindle, feed, power, torque and controller capabilities.
- [x] Define explicit, provenance-bearing axial envelope inputs for cutter, shank, holder and spindle; no dimensions inferred from names.
- [x] Import multiple fixture/stock solids from STEP and reject open/invalid solid inputs.
- [x] Apply explicit, operator-supplied WCS transforms to fixture and stock STEP bodies before comparison (native CI verified on 2026-12-27).
- [x] Build one native OpenCASCADE B-rep solid per declared coaxial cylindrical tool-envelope section; retain component identity, role, dimensions, frame, source and assembly revision (native CI verified on 2026-12-29; declared envelope approximation only).
- [x] Compare non-cutting shank/holder/spindle envelope components against static stock, fixtures and clamps while excluding intentional cutter engagement (native CI verified on 2026-12-29).
- [x] Add a conservative fixed-orientation swept-envelope check for non-cutting tool components against supplied static STEP obstacles; this is an over-approximation, not an exact collision certificate.
- [x] Add a fixed-spindle Cartesian 3-axis gauge-plane reachability/orientation preflight using an explicit machine profile (Python CI); this does not model moving machine-body geometry.
- Exact CAD for complex tool/holder/spindle shapes, moving machine-body geometry, clamp motion and rotary/variable-orientation kinematics remain future work.

## Phase 4 — process planning
- [x] First review-only tool candidate selector for confirmed holes, slots, pockets and profiles.
- [x] JSON job input and CLI report for operator-confirmed feature data.
- [x] Optional WCS/stock/workholding JSON feeds the setup validation report.
- [ ] Setup and orientation planning beyond a supplied, operator-defined WCS.
- [ ] Operation sequencing and rough/semi-finish/finish strategies.
- [ ] Expand tool selection for threads, counterbores, countersinks and chamfers with required geometry metadata.
- [ ] Validate tool/holder reach, gauge length and machine envelope using full assembly geometry.
- Cutting parameter recommendations with source and confidence.
- Human approval of each setup and operation.

## Phase 5 — toolpaths and verification
- [x] Integrate the upstream automatic hole-toolpath service behind a native preview command (NC disabled; collision scene not provided; runtime gate in CI).
- [x] Enforce full 8/8 hole-segment coverage in the pinned native CI fixture (8 operations / 665 moves).
- [x] Build normalized slot/pocket regions and generate automatic milling preview operations from recognized STEP topology (2 regions / 2 operations / 315 moves / 12 tool stages on the pinned fixture).
- [x] Run geometric pocket-path validation on the pinned fixture; report machine/fixture collision validation separately as not performed.
- [x] Trace the five generic missing-plunge warnings to the pinned upstream G73 chip-break entry semantics; annotate only verified cases in the ForgePilot report while preserving raw warnings and review status.
- [x] Convert supported hole-preview operations to machine-frame gauge-plane poses using an operator-supplied rigid STEP-world transform and matched measured tool envelope; run conservative non-cutting component sweeps (native CI verified on 2026-12-29).
- [ ] Establish and verify equivalent pose/reference semantics for slot and pocket preview moves before feeding them to swept clearance.
- [ ] Validate hole and slot/pocket previews across multiple independent STEP parts and registered tool libraries.
- [ ] Extend slot/pocket coverage to more complex islands, open boundaries, counterbore-like regions and external profiles.
- Integrate mature CAM algorithms rather than inventing geometry kernels.
- Stock-removal simulation and remaining-stock comparison.
- [ ] Expand swept analysis to changing tool orientation, rotary axes, moving machine bodies and clamp motion.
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
