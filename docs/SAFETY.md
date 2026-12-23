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

## NC preflight limitation

The current Python preflight scans only a small set of text words and declared spindle/feed/tool limits. It is not a G-code interpreter, controller emulator, backplotter, kinematic simulator or collision checker. A clean report is not a safety certificate. Unsupported syntax must be reviewed by a qualified person.

## Incident and audit trace

Every future planning result should record source file hashes, machine profile revision, tool/holder revisions, stock and fixture definition, algorithm version, warnings, operator decisions and validation evidence.
