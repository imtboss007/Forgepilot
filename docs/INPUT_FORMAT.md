# VMC job input and review report

ForgePilot currently accepts **operator-confirmed feature data** in JSON for the
review-only tool selection workflow. It does not yet extract these features from
STEP/DXF/PDF geometry or drawing annotations.

## Run

Install the project and development tools:

```bash
python -m pip install -e ".[dev]"
forgepilot-plan examples/vmc_tool_selection_job.json
```

Write the report to a file:

```bash
forgepilot-plan examples/vmc_tool_selection_job.json --output tool-review.json
```

## Input fields

- `material`: exact material label used in the tool library.
- `machine`: name, controller label, axis travel ranges, spindle/feed ceilings and axis count.
- `features`: confirmed feature kind, identifier, confidence, provenance and dimensions.
- `tool_assemblies`: tool geometry/rating plus holder identity, gauge length and holder RPM limit.

Supported automatic candidate matching is intentionally limited to:
- Through and blind holes: exact-diameter drill matching within 0.01 mm and flute reach.
- Slots and pockets: end mill that fits the supplied width and reaches the supplied depth.
- Outer profiles: end mill with sufficient flute reach.

Threaded holes, counterbores, countersinks, chamfers, freeform surfaces, missing
dimensions and unknown feature types return manual-review status. No feed or RPM
recommendation is made: report values are maximum declared ceilings only.

The report is not NC output and does not establish machining safety. The real
machine/controller, coordinate system, stock, workholding, tool/holder collision,
cutting data, postprocessor and simulation still require separate validation.
