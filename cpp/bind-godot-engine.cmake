# =======================================================================
# Add Godot engine sources to the project
# =======================================================================


set( GODOT_ENGINE_DIR "" CACHE STRING "path to godot engine sources" )

# check if user provided a valid path to Godot engine
if(NOT IS_DIRECTORY ${GODOT_ENGINE_DIR})
    message(WARNING "Provided path to Godot engine is invalid")
    return()
endif()

if(NOT EXISTS ${GODOT_ENGINE_DIR})
    message(WARNING "Provided path to Godot engine doesn't exist")
    return()
endif()


# =======================================================================
# Godot engine library setup/configuration.
# Not necessary, just provides better support in multiple IDEs
# for engine source code browsing, intellisense, and debugging
# =======================================================================

# populate source file list for the godot engine submodule
file(GLOB_RECURSE godot_engine_sources CONFIGURE_DEPENDS
    "${GODOT_ENGINE_DIR}/*.[hc]"
    "${GODOT_ENGINE_DIR}/*.[hc]pp"
)

# add the engine sources as a library so intellisense works in VS and VSCode
# (and any other IDEs that support CMake in a way where the information from
# the CMake build is fed into the IDE for additional context about the code
# when browsing/debugging). even though the engine is being added as a library here,
# the EXCLUDE_FROM_ALL option will prevent it from compiling. This is done
# purely for IDE integration so it's able to properly navigate the engine
# source code using features like "go do definition", or typical tooltips.
add_library(godot_engine EXCLUDE_FROM_ALL ${godot_engine_sources})

# Select the correct platform include directory for the current OS.
if(WIN32)
    set(_godot_platform_dir "platform/windows")
elseif(APPLE)
    set(_godot_platform_dir "platform/macos")
else()
    set(_godot_platform_dir "platform/linuxbsd")
endif()

# this is just a handful of additional include directories used by the engine.
# this isn't a complete list, I just add them as needed whenever I venture into
# code where the IDE can't find certain header files during engine source browsing.
target_include_directories(godot_engine PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/${_godot_platform_dir}"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/thirdparty/zlib"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/thirdparty/vulkan"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/thirdparty/vulkan/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/thirdparty/vulkan/include/vulkan"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/drivers/vulkan"
    SYSTEM "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/thirdparty/glad"
    SYSTEM "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/thirdparty/volk"
    SYSTEM "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/thirdparty/zstd"
    SYSTEM "${CMAKE_CURRENT_SOURCE_DIR}/extern/godot-engine/thirdparty/mbedtls/include"
)

# define a bunch of the same symbol definitions
# used when by the scons engine build. These build
# flags can differ based on the engine's build for
# your system. Update as needed for your setup.
target_compile_definitions(godot_engine PUBLIC
    $<$<CONFIG:Debug>:
        DEBUG_ENABLED
        DEBUG_METHODS_ENABLED
        DEV_ENABLED
    >
    $<$<PLATFORM_ID:Linux>:
        UNIX_ENABLED
        VK_USE_PLATFORM_XLIB_KHR
    >
    $<$<PLATFORM_ID:Darwin>:
        MACOS_ENABLED
        UNIX_ENABLED
        COREAUDIO_ENABLED
        COREMIDI_ENABLED
        VK_USE_PLATFORM_METAL_EXT
    >
    $<$<PLATFORM_ID:Windows>:
        WINDOWS_ENABLED
        WASAPI_ENABLED
        WINMIDI_ENABLED
        TYPED_METHOD_BIND
        NOMINMAX
        WIN32
        VK_USE_PLATFORM_WIN32_KHR
        _SCRT_STARTUP_WINMAIN=1
        $<$<CXX_COMPILER_ID:MSVC>:
            MSVC
        >
    >
    TOOLS_ENABLED
    NO_EDITOR_SPLASH
    GLAD_ENABLED
    GLES3_ENABLED
    GLES_OVER_GL
    VULKAN_ENABLED
    USE_VOLK
    MINIZIP_ENABLED
    BROTLI_ENABLED
    ZSTD_STATIC_LINKING_ONLY
)