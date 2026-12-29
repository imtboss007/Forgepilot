# ForgePilot application shell

The first application target is a Qt Quick workspace linked directly to the
ForgePilot native STEP bridge. It is intentionally built only when the native
backend is enabled:

```sh
cmake -S . -B build \
  -DFORGEPILOT_ENABLE_OPENAUTOPATH=ON \
  -DFORGEPILOT_BUILD_APP=ON
cmake --build build --target forgepilot-app
```

## Implemented in this milestone

- A responsive QML engineering workspace with a compact layout for narrow screens.
- Local STEP/STP file selection.
- Background STEP import through the existing OpenAutoPath / OpenCASCADE bridge.
- A live recognition summary for topology faces, holes, slots, pockets and outer profiles.
- A source-feature list and explicit NC-disabled / 3D-view-pending states.

The import runs away from the UI thread. The bridge reports only the recognition
data currently exposed by the native API; the shell does not infer machining
dimensions, work offsets or tool assignments.

## Not implemented yet

- Interactive B-rep rendering, selection or camera controls.
- Android document-provider access and the Android application package.
- Windows packaging, bundled dependencies, code signing or installer.
- Machine configuration, tool libraries, fixtures, operation planning,
  verification reports and controller postprocessors.
- Production NC generation or machine authorization.

Qt's open-source licensing is module-specific. This target uses Qt Quick,
Quick Controls and Quick Dialogs; do not add GPL-only Qt modules to a distributed
build without first reviewing their effect on the application's licensing.
Keep the required Qt notices, relinking mechanism and source availability for
the Qt libraries used in any distributable package.
