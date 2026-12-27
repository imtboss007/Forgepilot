cmake_minimum_required(VERSION 3.22)
project(ForgePilotNative LANGUAGES CXX)

option(
    FORGEPILOT_ENABLE_OPENAUTOPATH
    "Build the native STEP and feature-recognition backend using pinned OpenAutoPath"
    OFF
)

if(NOT FORGEPILOT_ENABLE_OPENAUTOPATH)
    message(STATUS
        "ForgePilot native backend is disabled. Set "
        "FORGEPILOT_ENABLE_OPENAUTOPATH=ON to fetch and build OpenAutoPath."
    )
    return()
endif()

include(FetchContent)

# Keep the upstream revision immutable. Do not replace this with a moving branch.
set(FORGEPILOT_OPENAUTOPATH_COMMIT
    "778ef2b19cf268fffcd8121e57930c05a3b28331"
    CACHE STRING "Pinned OpenAutoPath commit"
)

# Build reusable core libraries only. The optional Qt desktop application is not
# pulled into ForgePilot; its APIs are consumed through OpenAutoPath's core targets.
set(OAP_BUILD_GUI OFF CACHE BOOL "Disable OpenAutoPath desktop application" FORCE)
set(OAP_DEPLOY_RUNTIME OFF CACHE BOOL "Disable desktop runtime deployment" FORCE)
set(OAP_INSTALL_DEVELOPMENT OFF CACHE BOOL "Disable upstream SDK installation" FORCE)
option(FORGEPILOT_BUILD_UPSTREAM_TESTS
    "Build the pinned OpenAutoPath test targets" OFF
)
set(BUILD_TESTING ${FORGEPILOT_BUILD_UPSTREAM_TESTS}
    CACHE BOOL "Build upstream OpenAutoPath tests" FORCE)

FetchContent_Declare(
    OpenAutoPath
    GIT_REPOSITORY https://github.com/dialoug/OpenAutoPath.git
    GIT_TAG ${FORGEPILOT_OPENAUTOPATH_COMMIT}
    GIT_SHALLOW FALSE
)
FetchContent_MakeAvailable(OpenAutoPath)
FetchContent_GetProperties(
    OpenAutoPath SOURCE_DIR FORGEPILOT_OPENAUTOPATH_SOURCE_DIR
)

add_subdirectory(native)
