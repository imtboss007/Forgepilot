# Native STEP and feature-recognition backend

ForgePilot's native backend reuses the pinned upstream OpenAutoPath project rather than implementing another CAD geometry kernel.

## Current native capabilities

- STEP import through OpenAutoPath's AnalysisPipeline and OCCT/XCAF.
- Topology indexing through StepIndexer, preserving face identities.
- Hole recognition through FeatureRecognizer, including dimensions and source face identities where the upstream recognizer resolves them.
- Three-axis topology scans for slot, pocket and outer-profile candidates.
- A machine-readable recognition report.
- Neutral hole-toolpath and slot/pocket-toolpath previews using the pinned upstream planning algorithms.
- Static STEP B-rep comparison for stock/fixture and fixture/fixture pairs, including common-volume and minimum-distance checks.
- Operator-supplied rigid transforms from each STEP-local frame into the common machine frame.

Recognized topology and generated paths are reviewable engineering evidence, not manufacturing approval. The neutral preview commands do not generate controller-specific NC code.

## Neutral hole-toolpath preview

~~~sh
forgepilot-holepaths path/to/part.step path/to/tool-library.oaptl holepaths.json
~~~

The report retains setup face, tool identity, moves, feeds, diagnostics, coverage and structural validation. It does not load a complete machine and fixture collision scene, and cannot certify rapid links, clamps, shank/holder/spindle clearance or machine envelope. It sets nc_generated=false.

## Neutral slot and pocket-toolpath preview

~~~sh
forgepilot-pocketpaths path/to/part.step path/to/tool-library.oaptl pocketpaths.json
~~~

The command builds normalized pocket regions from recognized STEP topology and uses the upstream automatic milling planner. Its geometric path validation is not a full shop-floor collision certificate. Vise, clamps, holder/shank/spindle, machine envelope and controller are not fully modeled. It sets nc_generated=false.

## Static STEP solid workholding check

~~~sh
forgepilot-solid-check stock.step fixture.step [fixture2.step ...] --clearance-mm 1.0
~~~

The checker uses OCCT B-rep common-volume and minimum-distance operations. Optional 3x4 rigid transforms map each STEP-local frame into the machine frame. The operator must supply datum alignment and the STEP dimensions must be in millimetres. Scale, shear and reflection are rejected. This is a static check and does not sweep tools or validate machine kinematics.

## Native tool assembly envelope geometry

The Python domain model exports an explicit, versioned JSON contract. Example:

~~~python
import json
from forgepilot.domain import AxialCylinderEnvelope, ToolAssemblyEnvelope

assembly = ToolAssemblyEnvelope(
    "BT40 holder and endmill",
    100.0,
    (
        AxialCylinderEnvelope("holder", "holder", 25.0, -60.0, -10.0, "measured drawing rev C"),
        AxialCylinderEnvelope("shank", "shank", 5.0, -75.0, -60.0, "measured drawing rev C"),
        AxialCylinderEnvelope("cutter", "cutter", 5.0, -100.0, -75.0, "tool drawing rev A"),
    ),
    "assembly-rev-1",
)
with open("tool-envelope.json", "w", encoding="utf-8") as output:
    json.dump(assembly.to_native_payload(), output, indent=2)
~~~

Run the native bridge:

~~~sh
forgepilot-tool-assembly tool-envelope.json tool-assembly-report.json
~~~

The bridge creates one independent TopoDS_Solid per supplied segment using BRepPrimAPI_MakeCylinder, checks each solid with BRepCheck_Analyzer, and compares its volume with the declared radius and axial length. Component identity, role, dimensions, source, assembly revision and gauge-plane coordinate convention remain available in the native geometry structure and JSON report. Components are not fused.

**Accuracy boundary:** these B-reps are coaxial cylindrical envelope approximations, not exact CAD models of complex cutters, shanks, holders or spindle heads. Dimensions must be supplied by the operator; none are inferred. The present frame contract rejects segments extending above the gauge plane because that region requires an explicitly defined spindle frame. This stage constructs geometry only. It does not compare components with stock or fixtures, sweep them along toolpaths, validate machine kinematics, simulate stock removal or generate NC.

The synthetic example under examples/ is CI-only and is not a production tool assembly.

## Static tool assembly clearance

The native clearance API checks the declared **non-cutting** tool components (shank, holder and any supported spindle envelope) against supplied static stock, fixture or clamp solids. The operator supplies a rigid transform from the tool gauge-plane frame into the same machine frame used by the obstacle solids, plus a required minimum clearance in millimetres. Results retain component and obstacle identities, minimum distance, overlap volume and relation (interference, touching, clearance shortfall or separated).

Cutter components are intentionally excluded because cutter/workpiece contact can be the intended cutting engagement; this check must not misclassify that contact as a holder collision. A missing non-cutting component or obstacle is an error, not a clear result. This stage checks static poses only: it does not sweep along toolpaths, model a machine's moving axes, infer setup alignment, or certify safety. Cylindrical envelope accuracy limitations still apply.

The native API is `check_tool_assembly_clearance` in `forgepilot/tool_assembly_clearance.hpp`. The `forgepilot-tool-clearance` command exposes this static check to JSON tool envelopes and STEP obstacle scenes. Its report distinguishes successful report generation from the actual clear/blocked result. Native workflow command blocks use explicit fail-fast shell settings so a failed test cannot be masked by a later successful report command.

### Command-line static clearance scene

Build and run the CLI with a version-1 tool assembly envelope, the tool gauge-plane-to-machine transform, a required clearance in millimetres and one or more STEP obstacle models:

~~~sh
cmake --build build --target forgepilot-tool-clearance
forgepilot-tool-clearance tool-envelope.json gauge-to-machine.csv 1.0 stock.step fixture.step --report clearance.json
~~~

An optional obstacle transform can be supplied for a STEP obstacle that is not already aligned to the common machine frame:

~~~sh
forgepilot-tool-clearance tool-envelope.json gauge-to-machine.csv 1.0 stock.step fixture.step \
  --obstacle-transform fixture.step fixture-to-machine.csv \
  --report clearance.json
~~~

The report identifies every non-cutting component/obstacle pair, relation, minimum distance and intersection volume. A generated report has either \`static_clearance_passed\` or \`static_clearance_blocked\` status. Exit code 0 means the report was generated successfully, not that the scene is clear; consumers must inspect the JSON status. Invalid input or geometry errors return a non-zero execution error. The check remains static and depends on truthful dimensions and operator-supplied coordinate alignment.


## Swept non-cutting tool clearance

The swept-clearance engine checks shank/holder/spindle envelope motion along a polyline of **machine-frame tool gauge-plane origins**. It requires one fixed tool orientation for the supplied path. For each linear segment, the algorithm constructs a conservative cylinder that contains the translated cylindrical component: the radius is expanded by the transverse travel distance, and the axial interval is expanded by the signed axial travel. This is deliberately an over-approximation; it can report false-positive interference or insufficient clearance, but it does not silently assume the intermediate path is clear.

The path-pose JSON is intentionally separate from the neutral CAM preview. Existing hole/pocket preview moves expose \`from_mm\` and \`to_mm\`, but they do not yet carry a fully verified machine-frame gauge-plane pose transform. ForgePilot does **not** infer one. Only feed a pose file after the post/adapter has explicitly transformed the tool gauge-plane origin and fixed orientation into the same machine frame as the STEP obstacle models.

Example \`toolpath-gauge-poses.json\`:

~~~json
{
  "schema_version": 1,
  "units": "mm",
  "path_id": "reviewed-operation-001",
  "source": "setup-sheet and verified machine datum transform",
  "coordinate_frame": "machine_frame",
  "pose_reference": "tool_gauge_plane",
  "orientation_mode": "fixed",
  "rotation_work_to_machine": [1,0,0, 0,1,0, 0,0,1],
  "waypoints_machine_mm": [[0,0,100], [50,0,100], [50,40,100]]
}
~~~

Run the scene check:

~~~sh
forgepilot-tool-sweep-clearance tool-envelope.json toolpath-gauge-poses.json 1.0 stock.step fixture.step --report swept-clearance.json
~~~

Optional obstacle-local transforms use the same \`--obstacle-transform <step> <3x4.csv>\` syntax as the static CLI. Every report includes the conservative method, path source, coordinate contract, segment index, obstacle, measured lower-bound distance, relation, and explicit \`collision_certificate=false\` and \`nc_generated=false\`.

**Limitations:** fixed orientation only; no rotary/tilting axes, changing tool attitude, machine kinematics, stock removal, controller postprocessing or NC output. The conservative distance is a lower bound to the actual swept geometry, not an exact physical clearance. The pose file is not auto-generated from existing CAM previews until their setup coordinate transforms and gauge-plane reference are explicit and tested.


## Connecting neutral hole previews to swept clearance

OpenAutoPath's pinned hole strategy emits move coordinates in **STEP model-world** coordinates. Each hole frame is anchored at the resolved entry point, with the inward tool axis running from \`entry_mm\` to \`bottom_mm\`. ForgePilot's neutral hole preview identifies this frame and the path-point reference; it does not claim those points are already machine coordinates.

The measured tool envelope must include matching top-level \`tool_number\` and \`tool_id\` fields. Its cutter segment must describe the cutter-end reference position and diameter below the gauge plane. Convert the preview using an operator-supplied STEP-world-to-machine transform:

~~~sh
python -m pip install -e .
forgepilot-holepath-poses holepaths.json tool-envelope.json step-world-to-machine.csv tool-poses.json
forgepilot-tool-sweep-clearance tool-envelope.json tool-poses.json 1.0 stock.step fixture.step --report sweep-report.json
~~~

The adapter checks tool number, tool ID, cutter diameter, axis metadata and move continuity. It derives a fixed tool orientation from the operation axis and offsets the cutter-end reference to the gauge plane using the declared cutter Z minimum. Unmatched tools are listed as excluded; malformed matched operations fail closed. The swept CLI accepts the resulting \`paths[]\` bundle and reports each operation separately.

This bridge currently supports fixed-axis hole operations only. Slot/pocket pose mapping, variable tool orientation, rotary axes and machine kinematics remain separate work. Verify the STEP-to-machine transform direction, work datum, tool envelope, cutter-end reference and setup alignment before relying on a clearance result. Conservative sweeps can report false positives and are not collision certificates or NC authorization.


## Fixed-spindle 3-axis machine kinematics preflight

The machine pose preflight checks every converted tool gauge-plane waypoint against a **declared reachable AABB for the gauge-plane reference point**, and checks the tool's local +Z outward axis against the machine's fixed spindle direction. It requires a machine-frame, tool-gauge-plane pose bundle.

Example machine profile:

~~~json
{
  "schema_version": 1,
  "units": "mm",
  "kinematic_model": "fixed_spindle_cartesian_3axis",
  "machine_name": "VMC-1200",
  "controller": "controller profile",
  "supported_axes": 3,
  "tool_gauge_plane_reach_machine_mm": {
    "minimum": [0, 0, -500],
    "maximum": [1200, 600, 100]
  },
  "spindle_axis_outward_machine": [0, 0, 1],
  "orientation_tolerance_deg": 0.25
}
~~~

Run it after pose conversion:

~~~sh
forgepilot-machine-kinematics machine-kinematics.json tool-poses.json machine-kinematics-report.json
~~~

A blocked path means a gauge-plane point is outside the declared reachable envelope, the tool axis does not align with the fixed spindle axis, or the path contract is unsupported. 4/5-axis profiles are explicitly reported as unsupported by this validator. The reachable box must be provided for the gauge-plane point and must not be inferred by reusing a slide-travel figure without checking the machine's reference-point convention.

This is a kinematic reachability gate only. It does not simulate acceleration, velocity, jerk, servo following error, backlash, moving-table/head link geometry, machine-body collisions, fixtures or clamp motion. It is not a kinematics certificate or permission to run NC.


## Build

The native backend is optional. Python installation and Python CI do not fetch or compile OCCT/Qt dependencies.

Use a C++20 compiler and CMake 3.22+. Follow the pinned OpenAutoPath build guide for the supported platform, Qt 6.11.1 and OCCT 7.9.3.

~~~sh
cmake -S . -B build -DFORGEPILOT_ENABLE_OPENAUTOPATH=ON
cmake --build build --target forgepilot-step-recognize forgepilot-holepaths forgepilot-pocketpaths forgepilot-solid-check forgepilot-tool-assembly forgepilot-tool-clearance
~~~

The native backend requires upstream dependencies to be installed or made available as documented by OpenAutoPath. It is not a standalone Python-only feature.

## Upstream pin and licensing

The exact upstream commit is 778ef2b19cf268fffcd8121e57930c05a3b28331. The pin is explicit in the root CMakeLists.txt. Updating it requires fresh API, build, test and licence review.

OpenAutoPath's own code is MIT-licensed. Its THIRD_PARTY_NOTICES lists additional dependency and component licences. Those terms remain separate from ForgePilot's Apache-2.0 licence. Do not remove upstream attribution or third-party notices when distributing a build containing upstream code.

## Safety boundary

ForgePilot is not production-certified CNC software. A successful CI run or static geometry check is not permission to run a machine. The current tool-envelope geometry is an input representation and a separate review aid only. NC generation remains disabled in the neutral preview pipeline. Qualified manufacturing review, controller-specific validation, controlled prove-out and shop sign-off remain mandatory.
