cmake_minimum_required(VERSION 3.22)
project(game0317 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

include(FetchContent)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

# Full-detail CC0 humanoid (LOD0, 27,997 triangles, 56-bone rig, idle/walk/etc).
set(CHARACTER_DIR "\${CMAKE_CURRENT_SOURCE_DIR}/assets/characters")
set(CHARACTER_FILE "\${CHARACTER_DIR}/casual-walker.glb")
file(MAKE_DIRECTORY "\${CHARACTER_DIR}")
if(NOT EXISTS "\${CHARACTER_FILE}")
    file(DOWNLOAD
        "https://tevy.dev/models/casual-walker/v1/lod0.glb"
        "\${CHARACTER_FILE}"
        TLS_VERIFY ON
        STATUS CHARACTER_DOWNLOAD_STATUS
        SHOW_PROGRESS
    )
    list(GET CHARACTER_DOWNLOAD_STATUS 0 CHARACTER_DOWNLOAD_CODE)
    if(NOT CHARACTER_DOWNLOAD_CODE EQUAL 0)
        message(FATAL_ERROR "Could not download the CC0 character model: \${CHARACTER_DOWNLOAD_STATUS}")
    endif()
endif()

add_executable(game0317 src/main.cpp)
target_link_libraries(game0317 PRIVATE raylib)
