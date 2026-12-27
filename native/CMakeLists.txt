add_library(forgepilot_openautopath_bridge STATIC
    src/step_recognition.cpp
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
