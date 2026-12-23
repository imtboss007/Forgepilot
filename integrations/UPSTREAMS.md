# Upstream CAD/CAM integration register

This is an evaluation register, not a statement that these projects have already been integrated.

| Project | Candidate role | Licence / obligations | Current decision |
|---|---|---|---|
| [OpenAutoPath](https://github.com/dialoug/OpenAutoPath) | Main desktop CAD/CAM foundation; STEP, feature recognition, hole/pocket/profile paths, stock simulation | Repository reports MIT for its own code; embedded dependencies have separate licences. Review THIRD_PARTY_NOTICES and exact commit. | Primary candidate; inspect build, API seams, tests and limitations before pinning. |
| [FreeCAD](https://github.com/FreeCAD/FreeCAD) | CAD interoperability, Path workbench ecosystem, file import/export | LGPL family; verify exact version, modules, plugins and distribution requirements. | Evaluate as interoperability/algorithm source; avoid duplicating OpenAutoPath workflows. |
| [OpenCAMLib](https://github.com/aewallin/opencamlib) | Toolpath algorithms | LGPL-2.1-or-later | Candidate library; confirm API/build compatibility and preserve notices. |
| [OCCT](https://github.com/Open-Cascade-SAS/OCCT) | B-rep geometry kernel | LGPL-2.1 with OCCT exception | Geometry foundation; confirm version and distribution obligations. |
| [Clipper2](https://github.com/AngusJohnson/Clipper2) | 2D polygon offsets and operations | Boost Software License 1.0 | Candidate where geometry semantics match. |
| [PyCAM](https://github.com/SebKuzminsky/pycam) | Historical/reference CAM algorithms | Verify repository status and licence at exact revision | Research only until maintenance and compatibility are established. |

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
