add_library(forgepilot_openautopath_bridge STATIC
    src/step_recognition.cpp
    src/solid_collision.cpp
    src/tool_assembly_geometry.cpp
    src/tool_assembly_clearance.cpp
    src/tool_assembly_sweep_clearance.cpp
)
add_library(ForgePilot::OpenAutoPathBridge ALIAS forgepilot_openautopath_bridge)

target_compile_features(forgepilot_openautopath_bridge PUBLIC cxx_std_20)
target_include_directories(forgepilot_openautopath_bridge
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    PUBLIC
        "${FORGEPILOT_OPENAUTOPATH_SOURCE_DIR}/src"
)
target_link_libraries(forgepilot_openautopath_bridge
    PUBLIC
        OAP::Analysis
        OAP::Recognition
)

add_executable(forgepilot-step-recognize
    src/main.cpp
)
target_compile_features(forgepilot-step-recognize PRIVATE cxx_std_20)
target_link_libraries(forgepilot-step-recognize
    PRIVATE ForgePilot::OpenAutoPathBridge
)

add_executable(forgepilot-holepaths
    src/holepaths.cpp
)
target_compile_features(forgepilot-holepaths PRIVATE cxx_std_20)
target_link_libraries(forgepilot-holepaths
    PRIVATE
        ForgePilot::OpenAutoPathBridge
        OAP::ToolpathAdapter
        OAP::ToolLibrary
)

add_executable(forgepilot-pocketpaths
    src/pocketpaths.cpp
)
target_compile_features(forgepilot-pocketpaths PRIVATE cxx_std_20)
target_link_libraries(forgepilot-pocketpaths
    PRIVATE
        ForgePilot::OpenAutoPathBridge
        OAP::ToolpathAdapter
        OAP::ToolLibrary
)

add_executable(forgepilot-solid-check
    src/solidcheck.cpp
)
target_compile_features(forgepilot-solid-check PRIVATE cxx_std_20)
target_link_libraries(forgepilot-solid-check
    PRIVATE ForgePilot::OpenAutoPathBridge
)

add_executable(forgepilot-solid-collision-tests
    tests/solid_collision_tests.cpp
)
target_compile_features(forgepilot-solid-collision-tests PRIVATE cxx_std_20)
target_link_libraries(forgepilot-solid-collision-tests
    PRIVATE ForgePilot::OpenAutoPathBridge
)

add_executable(forgepilot-tool-assembly
    src/toolassembly.cpp
)
target_compile_features(forgepilot-tool-assembly PRIVATE cxx_std_20)
target_link_libraries(forgepilot-tool-assembly
    PRIVATE
        ForgePilot::OpenAutoPathBridge
        OAP::ToolLibrary
)

add_executable(forgepilot-tool-assembly-tests
    tests/tool_assembly_geometry_tests.cpp
)
target_compile_features(forgepilot-tool-assembly-tests PRIVATE cxx_std_20)
target_link_libraries(forgepilot-tool-assembly-tests
    PRIVATE ForgePilot::OpenAutoPathBridge
)

add_executable(forgepilot-tool-clearance-tests
    tests/tool_assembly_clearance_tests.cpp
)
target_compile_features(forgepilot-tool-clearance-tests PRIVATE cxx_std_20)
target_link_libraries(forgepilot-tool-clearance-tests
    PRIVATE ForgePilot::OpenAutoPathBridge
)

add_executable(forgepilot-tool-clearance
    src/toolclearance.cpp
)
target_compile_features(forgepilot-tool-clearance PRIVATE cxx_std_20)
target_link_libraries(forgepilot-tool-clearance
    PRIVATE
        ForgePilot::OpenAutoPathBridge
        OAP::ToolLibrary
)


add_executable(forgepilot-tool-sweep-clearance-tests
    tests/tool_assembly_sweep_clearance_tests.cpp
)
target_compile_features(forgepilot-tool-sweep-clearance-tests PRIVATE cxx_std_20)
target_link_libraries(forgepilot-tool-sweep-clearance-tests
    PRIVATE ForgePilot::OpenAutoPathBridge
)

add_executable(forgepilot-tool-sweep-clearance
    src/toolsweepclearance.cpp
)
target_compile_features(forgepilot-tool-sweep-clearance PRIVATE cxx_std_20)
target_link_libraries(forgepilot-tool-sweep-clearance
    PRIVATE
        ForgePilot::OpenAutoPathBridge
        OAP::ToolLibrary
)
