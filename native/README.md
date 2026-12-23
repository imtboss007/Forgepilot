# Native STEP and feature-recognition backend

ForgePilot's native backend reuses the pinned upstream
[OpenAutoPath](https://github.com/dialoug/OpenAutoPath) project rather than
reimplementing a CAD geometry kernel.

## What the current bridge does

The optional backend exposes:

- STEP import through OpenAutoPath's `AnalysisPipeline` and XCAF/OCCT.
- Topology indexing through `StepIndexer`, preserving stable face identities.
- Feature recognition through `FeatureRecognizer`.
- A command-line JSON summary containing recognized holes, slots, pockets and
  the source face IDs that support each feature.

It does **not** yet select ForgePilot tools from the recognized STEP geometry,
create toolpaths, simulate stock removal, generate controller-specific NC code
or certify machine/fixture/holder collision safety. Recognized face identities
are evidence for review, not manufacturing approval.

## Build

The backend is deliberately optional. The Python package and Python CI do not
fetch or compile OCCT/Qt dependencies.

Use a C++20 compiler and CMake 3.22+. Follow the pinned OpenAutoPath
[build guide](https://github.com/dialoug/OpenAutoPath/blob/778ef2b19cf268fffcd8121e57930c05a3b28331/BUILDING.md)
for the supported platform, Qt 6.11.1, OCCT 7.9.3 and dependency setup.

Configure and build the command:

```bash
cmake -S . -B build -DFORGEPILOT_ENABLE_OPENAUTOPATH=ON
cmake --build build --target forgepilot-step-recognize
```

Run:

```bash
forgepilot-step-recognize path/to/part.step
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
