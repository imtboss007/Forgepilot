find_package(
    Qt6 6.11 REQUIRED
    COMPONENTS Qml Quick QuickControls2 QuickDialogs2 Concurrent
)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(forgepilot-app
    main.cpp
)

qt_add_qml_module(forgepilot-app
    URI ForgePilot.App
    VERSION 1.0
    QML_FILES
        qml/Main.qml
    SOURCES
        step_import_controller.h
        step_import_controller.cpp
)

target_compile_features(forgepilot-app PRIVATE cxx_std_20)

target_link_libraries(forgepilot-app
    PRIVATE
        ForgePilot::OpenAutoPathBridge
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickDialogs2
        Qt6::Concurrent
)

set_target_properties(forgepilot-app PROPERTIES
    OUTPUT_NAME ForgePilot
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
