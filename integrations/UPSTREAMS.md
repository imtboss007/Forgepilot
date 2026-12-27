# Upstream CAD/CAM integration register

This is an evaluation register, not a statement that these projects have already been integrated.

| Project | Candidate role | Licence / obligations | Current decision |
|---|---|---|---|
| [OpenAutoPath](https://github.com/dialoug/OpenAutoPath) | STEP/XCAF loading, 3-axis feature recognition, machining libraries and stock simulation | MIT for upstream code; dependencies retain separate licences. Preserve upstream LICENSE and THIRD_PARTY_NOTICES. | Pinned optional native backend at `778ef2b19cf268fffcd8121e57930c05a3b28331`; ForgePilot bridge currently imports STEP and returns recognized feature/face identities. Toolpath API integration remains a separate milestone. |
| [FreeCAD](https://github.com/FreeCAD/FreeCAD) | CAD interoperability, Path workbench ecosystem, file import/export | LGPL family; verify exact version, modules, plugins and distribution requirements. | Evaluate as interoperability/algorithm source; avoid duplicating OpenAutoPath workflows. |
| [OpenCAMLib](https://github.com/aewallin/opencamlib) | Toolpath algorithms | LGPL-2.1-or-later | Candidate library; confirm API/build compatibility and preserve notices. |
| [OCCT](https://github.com/Open-Cascade-SAS/OCCT) | B-rep geometry kernel | LGPL-2.1 with OCCT exception | Geometry foundation; confirm version and distribution obligations. |
| [Clipper2](https://github.com/AngusJohnson/Clipper2) | 2D polygon offsets and operations | Boost Software License 1.0 | Candidate where geometry semantics match. |
| [PyCAM](https://github.com/SebKuzminsky/pycam) | Historical/reference CAM algorithms | Verify repository status and licence at exact revision | Research only until maintenance and compatibility are established. |

## OpenAutoPath native integration

ForgePilot pins OpenAutoPath to immutable commit
`778ef2b19cf268fffcd8121e57930c05a3b28331`. The optional CMake backend in
`CMakeLists.txt` fetches that exact revision and builds the upstream core
libraries without its desktop GUI. The original Python package and its tests do
not require CMake, Qt or OCCT because the native backend is disabled by default.

The current bridge uses upstream `OAP::Analysis` and `OAP::Recognition` APIs:
`AnalysisPipeline` reads STEP through XCAF/OCCT, `StepIndexer` preserves
topology identity, and `FeatureRecognizer` reports recognized holes, slots,
pockets and face IDs. The `forgepilot-step-recognize` executable emits a
JSON recognition summary. It does not yet assign ForgePilot tools, generate
toolpaths, simulate stock removal, postprocess NC or certify collisions.

See [native backend instructions](../native/README.md). Upstream's MIT licence
and third-party notices remain applicable to the fetched source and any
redistribution. ForgePilot's own source licence does not relicense dependency
code.

## Mandatory intake checklist for every upstream

- Confirm canonical repository and maintainer.
- Pin immutable commit SHA and release.
- Read root licence and all bundled third-party notices.
- Inspect dependencies, build scripts, telemetry and network requirements.
- Inspect open issues, recent commits, CI and test coverage.
- Build from a clean environment.
- Run upstream tests and ForgePilot integration tests.
- Document code copied, linked, wrapped or merely referenced.
- Retain attribution and provide corresponding source where required.
- Record known limitations and security advisories.

## OpenAutoPath known limitations from its project documentation

The upstream README states that the desktop application is currently Windows x64, while core modules are built/tested on Linux and macOS. Its documented surface machining is fixed-axis raster rather than simultaneous 5-axis; full collision certification for shanks, holders, fixtures and other components is not provided; NC export is reference output requiring target machine/controller validation. ForgePilot must not hide these limitations.
