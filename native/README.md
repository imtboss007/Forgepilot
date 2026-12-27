# Native STEP and feature-recognition backend

ForgePilot's native backend reuses the pinned upstream
[OpenAutoPath](https://github.com/dialoug/OpenAutoPath) project rather than
reimplementing a CAD geometry kernel.

## What the current bridge does

The optional backend exposes:

- STEP import through OpenAutoPath's `AnalysisPipeline` and XCAF/OCCT.
- Topology indexing through `StepIndexer`, preserving stable face identities.
- Hole recognition through `FeatureRecognizer`, including diameter, depth,
  entry/bottom coordinates and source face IDs where upstream recognition
  resolves those values.
- A Z/Y/X three-axis topology scan for blind-slot/blind-pocket face groups and
  outer-profile candidates, preserving root/terminal face identities.
- A command-line JSON report which retains the geometry/topology evidence above.

The Python planning adapter can use recognized hole diameter/depth to rank
matching drill candidates against the supplied tool/holder list. Slot/pocket
traces and outer profiles do not yet include the width/depth measurements
required by ForgePilot's selector and therefore remain manual-review items.
The recognition bridge alone does **not** create toolpaths or generate
controller-specific NC code. The separate hole and slot/pocket preview commands
below consume the recognized geometry using OpenAutoPath's machining planners.
Recognized geometry and face identities are evidence for review, not
manufacturing approval.

## Neutral hole-toolpath preview

A second native command can map recognized holes to the pinned OpenAutoPath
six-face setup resolver, load a registered `.oaptl` or FreeCAD `.fctl` tool
library, automatically choose registered tools and produce neutral hole
toolpath moves:

```bash
forgepilot-holepaths path/to/part.step path/to/tool-library.oaptl holepaths.json
```

The report retains setup face, T number, tool identity, move coordinates,
feeds, planning diagnostics, coverage and structural validation. This is a
**geometry/toolpath preview**, not controller output. This command currently
does not load a machine-specific fixture/stock collision scene and therefore
cannot certify rapid links, clamps, shank/holder/spindle clearance or machine
envelope. It intentionally sets `nc_generated=false` and must not be sent to
a machine.

Tool-library cutting speeds/feeds are copied from the library; they are not
calculated or endorsed by ForgePilot. The preview does not have a machine/fixture
collision scene and is not controller-specific NC. The example library under
`examples/` is synthetic CI data only and must not be used as production cutting data.

## Neutral slot and pocket-toolpath preview

The native slot/pocket command takes the three-axis inner-wire trace results,
builds normalized pocket regions from the STEP topology (including measured
region depth, floor area, boundary loops and islands), then uses the upstream
automatic milling-tool planner and clearing pipeline against the registered
end mills:

```bash
forgepilot-pocketpaths path/to/part.step path/to/tool-library.oaptl pocketpaths.json
```

The report includes each source face group, selected tool stages, generated
moves, region-build failures, structural validation and the upstream geometric
safety-validation result. The geometric validation checks the generated
toolpath against the recognized region and protected part geometry. It is not
a complete shop-floor collision certificate: the command does not model the
vise, clamps, holder/shank/spindle assembly, machine envelope or controller.
It sets `nc_generated=false`; the report is only a reviewable path proposal.

## Build

The backend is deliberately optional. The Python package and Python CI do not
fetch or compile OCCT/Qt dependencies.

Use a C++20 compiler and CMake 3.22+. Follow the pinned OpenAutoPath
[build guide](https://github.com/dialoug/OpenAutoPath/blob/778ef2b19cf268fffcd8121e57930c05a3b28331/BUILDING.md)
for the supported platform, Qt 6.11.1, OCCT 7.9.3 and dependency setup.

Configure and build the command:

```bash
cmake -S . -B build -DFORGEPILOT_ENABLE_OPENAUTOPATH=ON
cmake --build build --target forgepilot-step-recognize forgepilot-holepaths forgepilot-pocketpaths
```

Run:

```bash
forgepilot-step-recognize path/to/part.step > recognition.json
forgepilot-plan examples/vmc_machine_tool_setup.json \
  --recognition-report recognition.json
```

The executable prints JSON to standard output. Its output location depends on
the CMake generator and build configuration. The native backend requires the
upstream dependencies to be installed or made available as documented by
OpenAutoPath; it is not a standalone Python-only feature.

## Pin and licensing

The exact upstream commit is
`778ef2b19cf268fffcd8121e57930c05a3b28331`. The pin is explicit in the root
`CMakeLists.txt`. Updating it requires a fresh API, build, test and licence
review.

OpenAutoPath's own code is MIT-licensed. Its `THIRD_PARTY_NOTICES.md` lists
additional dependency and component licences. Those terms remain separate from
ForgePilot's Apache-2.0 licence. Do not remove upstream attribution or
third-party notices when distributing a build that contains upstream code.
