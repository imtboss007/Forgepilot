# VMC job input and review report

ForgePilot accepts **operator-confirmed feature data** in JSON for the
review-only Python selector. Its optional native backend imports STEP files,
recognises hole geometry, and traces three-axis slot/pocket and outer-profile
topology. A separate native command builds machinable slot/pocket regions from
the traced topology and sends those regions to the upstream milling planner.
DXF/PDF drawing annotation extraction is not implemented.

## Run

Install the project and development tools:

~~~bash
python -m pip install -e ".[dev]"
forgepilot-plan examples/vmc_tool_selection_job.json
~~~

After building the optional native backend and running the STEP recognizer:

~~~bash
forgepilot-step-recognize part.step > recognition.json
forgepilot-plan examples/vmc_machine_tool_setup.json --recognition-report recognition.json
~~~

The repository includes a synthetic recognition report and machine/tool
example for testing the adapter. They are not real machine settings or a real
part drawing.

Write the report to a file:

~~~bash
forgepilot-plan examples/vmc_tool_selection_job.json --output tool-review.json
~~~

## Input fields

- material: exact material label used in the tool library.
- machine: name, controller label, axis travel ranges, spindle/feed ceilings and axis count.
- features: confirmed feature kind, identifier, optional confidence, provenance and dimensions. A missing confidence remains unknown; ForgePilot does not invent a recognition score.
- --recognition-report: optional JSON output from forgepilot-step-recognize. Recognized hole diameter/depth are passed into the drill candidate selector. Slot/pocket face groups and outer-profile traces are retained in the Python report as review evidence; this Python selector does not build their native machining regions or paths.
- tool_assemblies: tool geometry/rating plus holder identity, gauge length and holder RPM limit.
- workholding: optional setup definition containing a WCS origin in machine coordinates, a right-handed orthonormal WCS-to-machine rotation matrix, stock dimensions and origin in WCS coordinates, fixture/clamp keep-out AABBs in machine coordinates, and a clearance margin.

### Workholding coordinate contract

All positions and dimensions are millimetres. A work-coordinate point is
transformed into machine coordinates by:

~~~text
machine_point = WCS_origin_machine + rotation_work_to_machine * work_point
~~~

The rotation matrix is row-major and must be orthonormal and right-handed.
Stock origin is its minimum-corner coordinate in WCS space; stock extends in
the positive local X, Y and Z directions by the declared dimensions. Fixture
keep-out minimum/maximum coordinates are already in machine space.

The validator transforms the eight stock corners and encloses them in a
machine-coordinate axis-aligned bounding box. It checks stock and fixture
envelopes against declared axis travel and reports potential AABB overlaps
after applying the clearance margin. Missing fixture data is reported as
not supplied, never as verified clear.

The example WCS and fixture dimensions are synthetic demonstration data.
Replace them with measured machine/setup values; do not copy them into a real
machine without verification.

Supported automatic candidate matching is intentionally limited to:
- Through and blind holes: exact-diameter drill matching within 0.01 mm and flute reach.
- Slots and pockets: end mill that fits the supplied width and reaches the supplied depth.
- Outer profiles: end mill with sufficient flute reach.

Threaded holes, counterbores, countersinks, chamfers, freeform surfaces, missing
dimensions and unknown feature types return manual-review status. No feed or RPM
recommendation is made: report values are maximum declared ceilings only.

For native recognized holes, the upstream geometry report includes source face IDs and entry/bottom coordinates. The Python tool selector uses the reported diameter and depth for candidate matching only; it does not independently verify tolerances, coordinate systems, entry direction, drilling cycle or toolpath clearance.

## Exact static STEP solid workholding check

The native solid checker compares a stock STEP model against one or more fixture
STEP models, then checks fixture-to-fixture pairs. Each file may contain multiple
closed solids. Open shells and invalid solids are rejected.

All STEP geometry and transform translations must be in **millimetres**.
Each model may remain in its own local STEP frame when a measured local-to-machine
transform is supplied. A transform is a row-major 3x4 rigid matrix:

~~~text
r00, r01, r02, tx
r10, r11, r12, ty
r20, r21, r22, tz
~~~

The 3x3 part must be orthonormal and right-handed (determinant +1); scale,
reflection and shear are rejected. Translation values are millimetres. Store
the 12 numbers in a CSV or whitespace-separated file. The checker never
estimates a transform from geometry.

Build and run:

~~~bash
cmake --build build-native --target forgepilot-solid-check
forgepilot-solid-check stock.step vise.step clamp-left.step \
  --stock-transform stock-local-to-machine.csv \
  --fixture-transform vise.step vise-local-to-machine.csv \
  --fixture-transform clamp-left.step clamp-local-to-machine.csv \
  --clearance-mm 2.0
~~~

Omit a transform option only when that STEP file is already aligned to the
machine coordinate frame. The report records the applied matrix and its
source file for every model. The repository's identity transform example is
only a syntax/CI fixture, not a machine setup.

The checker uses OpenCASCADE B-rep common-volume calculation to identify
positive-volume interference and minimum solid-to-solid distance to classify
touching, clearance shortfalls, or separation. The requested clearance is in
millimetres. A static result of separated means only that the supplied STEP
solids meet the requested pairwise distance at their current fixed positions.

This is **not** a toolpath sweep or machine simulation. It does not check a
cutter, shank, holder, spindle head, changing clamp position, machine body,
kinematics, stock removal, or postprocessor output. It cannot certify that a
machining operation is safe. All results require qualified engineering review.

## Native milling preview

After building the optional native backend and loading a registered OpenAutoPath
tool library, run:

~~~bash
forgepilot-pocketpaths part.step tool-library.oaptl pocketpaths.json
~~~

This command uses native face/wire topology to build normalized slot/pocket
regions and returns their depth, floor area, boundaries, islands, tool stages,
moves and upstream geometric validation results. It does not infer missing
drawing tolerances or material specifications. It does not output controller
NC and does not model the actual vise, clamps, holder/shank/spindle assembly
or machine envelope.

The Python tool-selection report and native geometry/path reports are not NC
output and do not establish complete machining safety. Workholding AABB checks
are only a setup-data sanity layer, not full solid collision validation. The real
machine/controller, coordinate system, stock, workholding, tool/holder collision,
cutting data, postprocessor and target-machine simulation still require separate
validation.
