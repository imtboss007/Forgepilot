# VMC job input and review report

ForgePilot accepts **operator-confirmed feature data** in JSON for the
review-only tool selection workflow. Its optional native backend also imports
STEP files and recognises hole geometry plus three-axis slot/pocket/profile
topology. DXF/PDF drawing annotation extraction is not implemented.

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
- `--recognition-report`: optional JSON output from `forgepilot-step-recognize`. Recognized hole diameter/depth are passed into the drill candidate selector. Slot/pocket face groups and outer-profile traces are included for review but remain manual-review items until required widths/depths are measured. The original native geometry and face-ID evidence is retained in the output report.
- `tool_assemblies`: tool geometry/rating plus holder identity, gauge length and holder RPM limit.

Supported automatic candidate matching is intentionally limited to:
- Through and blind holes: exact-diameter drill matching within 0.01 mm and flute reach.
- Slots and pockets: end mill that fits the supplied width and reaches the supplied depth.
- Outer profiles: end mill with sufficient flute reach.

Threaded holes, counterbores, countersinks, chamfers, freeform surfaces, missing
dimensions and unknown feature types return manual-review status. No feed or RPM
recommendation is made: report values are maximum declared ceilings only.

For native recognized holes, the upstream geometry report includes source face IDs and entry/bottom coordinates. The Python tool selector uses the reported diameter and depth for candidate matching only; it does not independently verify tolerances, coordinate systems, entry direction, drilling cycle or toolpath clearance.

The report is not NC output and does not establish machining safety. The real
machine/controller, coordinate system, stock, workholding, tool/holder collision,
cutting data, postprocessor and simulation still require separate validation.
