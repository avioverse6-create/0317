cmake_minimum_required(VERSION 3.22)
project(game0317 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
if(ANDROID)
    set(PLATFORM Android CACHE STRING "" FORCE)
    set(WITH_PIC ON CACHE BOOL "" FORCE)
endif()

include(FetchContent)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

# Full-detail CC0 humanoid (LOD0, 27,997 triangles, 56-bone rig, idle/walk/etc).
set(CHARACTER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/characters")
set(CHARACTER_FILE "${CHARACTER_DIR}/casual-walker.glb")
file(MAKE_DIRECTORY "${CHARACTER_DIR}")
if(NOT EXISTS "${CHARACTER_FILE}")
    file(DOWNLOAD
        "https://tevy.dev/models/casual-walker/v1/lod0.glb"
        "${CHARACTER_FILE}"
        TLS_VERIFY ON
        STATUS CHARACTER_DOWNLOAD_STATUS
        SHOW_PROGRESS
    )
    list(GET CHARACTER_DOWNLOAD_STATUS 0 CHARACTER_DOWNLOAD_CODE)
    if(NOT CHARACTER_DOWNLOAD_CODE EQUAL 0)
        message(FATAL_ERROR "Could not download the CC0 character model: ${CHARACTER_DOWNLOAD_STATUS}")
    endif()
endif()

# CC0 ambientCG 1K PNG base-colour maps. GTA/SA-MP texture dumps are not
# redistributed here because their repository has no reuse license.
set(TEXTURE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures")
file(MAKE_DIRECTORY "${TEXTURE_DIR}")

function(fetch_cc0_texture asset_id output_name)
    set(zip_file "${CMAKE_CURRENT_BINARY_DIR}/${asset_id}_1K-PNG.zip")
    set(extract_dir "${CMAKE_CURRENT_BINARY_DIR}/${asset_id}_textures")
    set(output_file "${TEXTURE_DIR}/${output_name}")
    if(NOT EXISTS "${output_file}")
        file(DOWNLOAD
            "https://ambientcg.com/get?file=${asset_id}_1K-PNG.zip"
            "${zip_file}"
            TLS_VERIFY ON
            STATUS DOWNLOAD_STATUS
            SHOW_PROGRESS
        )
        list(GET DOWNLOAD_STATUS 0 DOWNLOAD_CODE)
        if(NOT DOWNLOAD_CODE EQUAL 0)
            message(FATAL_ERROR "Could not download CC0 texture ${asset_id}: ${DOWNLOAD_STATUS}")
        endif()
        file(ARCHIVE_EXTRACT INPUT "${zip_file}" DESTINATION "${extract_dir}")
        file(GLOB texture_candidates "${extract_dir}/${asset_id}_1K_Color.png")
        list(LENGTH texture_candidates texture_count)
        if(texture_count EQUAL 0)
            message(FATAL_ERROR "Base-colour PNG missing in ${asset_id} archive")
        endif()
        list(GET texture_candidates 0 texture_source)
        file(COPY_FILE "${texture_source}" "${output_file}" ONLY_IF_DIFFERENT)
    endif()
endfunction()

fetch_cc0_texture("Asphalt004" "ground.png")
fetch_cc0_texture("Concrete049" "wall.png")

if(ANDROID)
    # Package game assets at APK path assets/assets/... to match LoadTexture/LoadModel paths.
    set(APK_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/assets")
    file(MAKE_DIRECTORY "${APK_ASSET_DIR}")
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/assets/" DESTINATION "${APK_ASSET_DIR}")
endif()

if(ANDROID)
    # NativeActivity loads this shared library; raylib provides android_main().
    add_library(game0317 SHARED src/main.cpp)
    target_link_libraries(game0317 PRIVATE raylib android log EGL GLESv2 OpenSLES)
else()
    add_executable(game0317 src/main.cpp)
    target_link_libraries(game0317 PRIVATE raylib)
endif()
