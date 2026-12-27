# CNC safety and validation policy

ForgePilot is manufacturing engineering software. Incorrect output can damage equipment, tooling and workpieces and can seriously injure people.

## Non-negotiable rules

1. Never claim a generated program is safe solely because it parses or passes a unit test.
2. Never send NC directly to a machine from an experimental build.
3. Never guess unknown machine, controller, tool, holder, fixture, stock, datum or offset data.
4. Fail closed on unsupported controller codes, macros, cycles and coordinate transformations.
5. Keep a human approval gate before postprocessing release and before machine execution.
6. Preserve input model, drawing, machine/tool library revisions, planning decisions and validation reports.
7. Clearly distinguish geometric simulation, static text checks and actual machine-level verification.

## Required validation layers

- Input: units, scale, model validity, coordinate frame, stock and datum consistency.
- Geometry: feature recognition confidence, tolerance evidence and ambiguous topology.
- Process: tool suitability, reach, engagement, material compatibility and setup sequence.
- Machine: axis travel, spindle/feed/power/torque envelopes and kinematic limits.
- Collision: cutter, shank, holder, spindle head, fixture, clamps and workpiece.
- Stock: material-removal simulation, gouge checks and remaining-stock checks.
- Postprocessor: exact controller dialect, offsets, canned cycles, arcs, tool changes and machine-specific conventions.
- Release: qualified review, controlled prove-out, single-block/dry-run procedures and shop sign-off.

## Workholding setup validator boundary

The current setup validator checks a supplied WCS transform, transforms the
stock corners, compares the stock bounding box and fixture/clamp keep-out
bounding boxes against declared machine travel, and flags possible box
overlaps using a stated clearance margin. It does not load fixture solids,
compute exact solid intersections, sweep tools or holders along toolpaths,
model vise/clamp actuation, or simulate machine kinematics. An AABB result of
no overlap is not proof of safe clearance. A blocked result is a conservative
review flag, not a confirmed physical collision. Engineer review remains
mandatory and the report never grants machine-execution approval.

## Static STEP solid workholding check limitation

The native solid checker imports closed solids through the pinned OpenAutoPath
STEP/XCAF pipeline, then uses OpenCASCADE B-rep common-volume and minimum-distance
operations for fixed stock/fixture and fixture/fixture pairs. Each STEP file
must use millimetres. Operators may supply a measured local-to-machine rigid
transform as a 3x4 matrix; the rotation must be orthonormal and right-handed.
Scale, shear and reflection are rejected. Omitted transforms mean the operator
asserts that the STEP file is already machine-frame aligned. ForgePilot does
not infer datums or estimate alignment.

The supplied transform and its source file are preserved in the result report.
The transform is applied to a copied B-rep before comparison; it does not
change the original STEP input. Incorrect but mathematically valid offsets can
still produce misleading results, so datum provenance and setup measurements
must be checked by the operator.

This check is static. It does not sweep cutters or holders, model clamp motion,
check machine-body geometry or kinematics, or simulate material removal.
"Separated" is not a machining safety certificate. "Interference", "touching"
and "clearance shortfall" are review-blocking findings, not an automatic machine
control signal. Human review and a separate qualified CAM simulation remain
mandatory.

## Native geometry and toolpath preview limitation

The optional native OpenAutoPath bridge can import STEP geometry, recognize hole
and three-axis slot/pocket/profile topology, build normalized slot/pocket
regions, and produce neutral hole or pocket toolpath proposals. The upstream
geometric validation is not a full shop-floor collision certificate. Current
preview commands do not have a complete machine and fixture scene: vise/clamps,
holder and shank geometry, spindle head, machine envelope, actual controller
limits and controller-specific postprocessing are not fully validated. A
geometric path preview or successful CI run must never be interpreted as
permission to execute on a CNC machine. NC generation remains disabled.

## NC preflight limitation

The current Python preflight scans only a small set of text words and declared
spindle/feed/tool limits. It is not a G-code interpreter, controller emulator,
backplotter, kinematic simulator or collision checker. A clean report is not
a safety certificate. Unsupported syntax must be reviewed by a qualified person.

## Incident and audit trace

Every future planning result should record source file hashes, machine profile revision, tool/holder revisions, stock and fixture definition, algorithm version, warnings, operator decisions and validation evidence.

## Explicit tool assembly envelope data contract

ForgePilot accepts typed, operator-supplied coaxial cylinder envelope segments
for cutter, shank, holder and spindle components. Every segment requires a
positive radius, axial limits relative to the gauge plane, a component identity
and a geometry source/revision. Negative Z points from the gauge plane toward
the workpiece. No radius or axial dimension is inferred from a tool or holder
name.

The native integration consumes the versioned JSON representation exported by
the Python ToolAssemblyEnvelope model. It creates one independent OpenCASCADE
TopoDS_Solid per declared axial segment, validates each B-rep, and preserves
component name, role, dimensions, geometry source, assembly revision and
coordinate convention. The native CLI report records the geometry type and
its accuracy class.

The generated geometry is a coaxial cylinder envelope based only on the
operator-supplied measurements. It is not exact CAD for a stepped, tapered,
eccentric or otherwise complex cutter/holder/spindle. The current input
contract bounds segments at or below the gauge plane; spindle geometry above
that plane needs a separately defined frame and is rejected rather than
silently clipped. This stage constructs geometry only: it does not compare
components to stock/fixtures, sweep them along toolpaths, validate machine
kinematics, simulate stock removal or grant execution approval. NC remains
disabled and qualified engineer review remains mandatory.
