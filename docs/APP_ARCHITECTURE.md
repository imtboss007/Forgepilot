# ForgePilot application architecture

## Decision

Use one Qt Quick / QML application with a C++ engineering layer. The same CMake
application target is intended to serve Windows desktop and Android, while the
existing native ForgePilot bridge remains the geometry and CAM execution layer.

This decision follows the repository's current dependency base: Qt 6 is already
pinned in the native CI environment and OpenAutoPath exposes reusable C++ APIs.
The first application screen therefore calls the native STEP import and
recognition API directly; it does not launch a second process or display
hard-coded sample geometry.

## Current boundary

- QML owns presentation, navigation and responsive layout.
- `StepImportController` owns asynchronous STEP intake and exposes typed results
  to QML.
- The native `ForgePilot::OpenAutoPathBridge` remains responsible for
  OpenCASCADE/XCAF import and supported feature recognition.
- The current bridge surfaces topology counts and supported hole, slot, pocket
  and profile recognition data.
- No tool assignment, machine datum, workholding, stock removal, NC generation
  or machine authorization is implied by a successful import.

## Cross-platform constraints

The QML workspace is designed to adapt to narrow and wide windows, but this
first build only accepts local filesystem URLs. Android's document-provider
content URIs are not yet handled. Android packaging also requires a verified
OpenCASCADE / OpenAutoPath cross-build and matching Qt Android toolchain; Qt
framework support alone does not make the ForgePilot native engine Android-ready.

Windows packaging still needs dependency collection, installer creation and
release validation. The official Qt Windows deployment tool can collect the
Qt runtime libraries and QML plugins, but the ForgePilot native dependencies
must also be bundled and tested.

## Licensing and module policy

Qt's open-source modules have module-specific terms. Keep the UI on the Qt
Quick, Quick Controls and Quick Dialogs modules selected by the application
target. Before adding modules, review the exact Qt module licence and bundled
third-party notices for the version being distributed. Do not silently add
GPL-only modules to a build intended to keep a different licence. For a
redistributable LGPL build, include Qt notices, provide the required source
availability and preserve the user's ability to relink/replace Qt libraries.

The ForgePilot repository's Apache-2.0 licence does not relicense Qt,
OpenAutoPath, OpenCASCADE or their dependencies.

## Build

```sh
cmake -S . -B build \
  -DFORGEPILOT_ENABLE_OPENAUTOPATH=ON \
  -DFORGEPILOT_BUILD_APP=ON
cmake --build build --target forgepilot-app
```

The native CI workflow builds this target with the same pinned Qt and OCCT
environment used by the native backend. Windows and Android release builds
remain separate validation gates.

## References

- Qt QML application with CMake:
  https://doc.qt.io/qt-6.11/cmake-build-qml-application.html
- Qt for Android:
  https://doc.qt.io/qt-6/android.html
- Qt Windows deployment:
  https://doc.qt.io/QT-6/windows-deployment.html
- Qt licensing:
  https://doc.qt.io/QT-6/licensing.html
