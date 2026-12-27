# VMC job input and review report

ForgePilot accepts **operator-confirmed feature data** in JSON for the
review-only Python selector. Its optional native backend imports STEP files,
recognises hole geometry, and traces three-axis slot/pocket and outer-profile
topology. A separate native command builds machinable slot/pocket regions from
the traced topology and sends those regions to the upstream milling planner.
DXF/PDF drawing annotation extraction is not implemented.

## Run

Install the project and development tools:

```bash
python -m pip install -e ".[dev]"
forgepilot-plan examples/vmc_tool_selection_job.json
```

After building the optional native backend and running `forgepilot-step-recognize
part.step > recognition.json`, combine the recognised geometry with a separate
machine/tool-library file:

```bash
forgepilot-plan examples/vmc_machine_tool_setup.json \\\
  --recognition-report recognition.json
```

The repository includes a **synthetic** recognition report and machine/tool
example for testing the adapter. They are not real machine settings or a real
part drawing.

Write the report to a file:

```bash
forgepilot-plan examples/vmc_tool_selection_job.json --output tool-review.json
```

## Input fields

- `material`: exact material label used in the tool library.
- `machine`: name, controller label, axis travel ranges, spindle/feed ceilings and axis count.
- `features`: confirmed feature kind, identifier, optional confidence, provenance and dimensions. A missing confidence remains unknown; ForgePilot does not invent a recognition score.
- `--recognition-report`: optional JSON output from `forgepilot-step-recognize`. Recognized hole diameter/depth are passed into the drill candidate selector. Slot/pocket face groups and outer-profile traces are retained in the Python report as review evidence; this Python selector does not build their native machining regions or paths.
- `tool_assemblies`: tool geometry/rating plus holder identity, gauge length and holder RPM limit.

Supported automatic candidate matching is intentionally limited to:
- Through and blind holes: exact-diameter drill matching within 0.01 mm and flute reach.
- Slots and pockets: end mill that fits the supplied width and reaches the supplied depth.
- Outer profiles: end mill with sufficient flute reach.

Threaded holes, counterbores, countersinks, chamfers, freeform surfaces, missing
dimensions and unknown feature types return manual-review status. No feed or RPM
recommendation is made: report values are maximum declared ceilings only.

For native recognized holes, the upstream geometry report includes source face IDs and entry/bottom coordinates. The Python tool selector uses the reported diameter and depth for candidate matching only; it does not independently verify tolerances, coordinate systems, entry direction, drilling cycle or toolpath clearance.

## Native milling preview

After building the optional native backend and loading a registered OpenAutoPath
tool library, run:

```bash
forgepilot-pocketpaths part.step tool-library.oaptl pocketpaths.json
```

This command uses native face/wire topology to build normalized slot/pocket
regions and returns their depth, floor area, boundaries, islands, tool stages,
moves and upstream geometric validation results. It does not infer missing
drawing tolerances or material specifications. It does not output controller
NC and does not model the actual vise, clamps, holder/shank/spindle assembly
or machine envelope.

The Python tool-selection report and native geometry/path reports are not NC
output and do not establish complete machining safety. The real machine/controller,
coordinate system, stock, workholding, tool/holder collision, cutting data,
postprocessor and target-machine simulation still require separate validation.
