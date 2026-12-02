cmake_minimum_required(VERSION 3.25)
project(CPRPC VERSION 1.0.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cprpc_core STATIC src/presence.cpp src/locale.cpp)
target_include_directories(cprpc_core PUBLIC src)
if(MSVC)
    target_compile_options(cprpc_core PUBLIC /utf-8)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(cprpc_tests tests/presence.cpp)
    target_link_libraries(cprpc_tests PRIVATE cprpc_core)
    add_test(NAME presence COMMAND cprpc_tests)
endif()

option(CPRPC_BUILD_PLUGIN "Build the Windows RED4ext plugin" ${WIN32})
if(NOT CPRPC_BUILD_PLUGIN)
    message(STATUS "CPRPC: core tests only; no CPRPC.dll will be built")
endif()
option(CPRPC_ENABLE_ARTWORK "Enable registered night_city and cprpc Discord assets" OFF)
set(DISCORD_SDK_ROOT "" CACHE PATH "Optional explicit Discord Social SDK root; auto-detected if empty")
set(CPRPC_APPLICATION_ID "787443973538971748" CACHE STRING "Public Discord application ID")
if(CPRPC_BUILD_PLUGIN)
    if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "CPRPC requires Windows x64 and MSVC")
    endif()
    string(LENGTH "${CPRPC_APPLICATION_ID}" CPRPC_ID_LENGTH)
    if(NOT CPRPC_APPLICATION_ID MATCHES "^[1-9][0-9]+$" OR
       CPRPC_ID_LENGTH GREATER 20 OR
       (CPRPC_ID_LENGTH EQUAL 20 AND CPRPC_APPLICATION_ID STRGREATER "18446744073709551615"))
        message(FATAL_ERROR "Set CPRPC_APPLICATION_ID to your public Discord application ID")
    endif()
    # Resolve one complete SDK root rather than mixing cached paths across SDK versions.
    set(_sdk_candidates "${DISCORD_SDK_ROOT}"
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor"
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/discord_social_sdk")
    set(_sdk_required include/discordpp.h include/cdiscord.h
        lib/release/discord_partner_sdk.lib bin/release/discord_partner_sdk.dll
        License-Notices.txt)
    set(_sdk_found "")
    set(_sdk_report "")
    foreach(_root IN LISTS _sdk_candidates)
        if(_root STREQUAL "")
            continue()
        endif()
        set(_missing "")
        foreach(_file IN LISTS _sdk_required)
            if(NOT EXISTS "${_root}/${_file}" OR IS_DIRECTORY "${_root}/${_file}")
                list(APPEND _missing "${_file}")
            endif()
        endforeach()
        if(NOT _missing)
            set(_sdk_found "${_root}")
            break()
        endif()
        string(APPEND _sdk_report "\n  ${_root}: missing ${_missing}")
    endforeach()
    if(NOT _sdk_found)
        message(FATAL_ERROR "CPRPC: no complete Windows release Discord SDK found.${_sdk_report}\nSet DISCORD_SDK_ROOT to the SDK folder or place its include, bin, lib and License-Notices.txt directly under vendor/.")
    endif()
    message(STATUS "CPRPC: Discord SDK found at ${_sdk_found}")
    set(DISCORD_INCLUDE_DIR "${_sdk_found}/include")
    set(DISCORD_LIBRARY "${_sdk_found}/lib/release/discord_partner_sdk.lib")
    set(DISCORD_RUNTIME "${_sdk_found}/bin/release/discord_partner_sdk.dll")
    set(DISCORD_NOTICES "${_sdk_found}/License-Notices.txt")

    include(FetchContent)
    set(RED4EXT_HEADER_ONLY ON CACHE BOOL "" FORCE)
    set(RED4EXT_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(red4ext_sdk
        GIT_REPOSITORY https://github.com/wopss/RED4ext.SDK.git
        GIT_TAG a34f0ad0a9e4f37cbe1fe001e4ff68c2949d0665)
    FetchContent_MakeAvailable(red4ext_sdk)

    add_library(CPRPC SHARED src/plugin.cpp src/game_state.cpp src/arc_settings.cpp)
    target_include_directories(CPRPC PRIVATE "${DISCORD_INCLUDE_DIR}")
    target_link_libraries(CPRPC PRIVATE cprpc_core RED4ext::SDK "${DISCORD_LIBRARY}")
    target_compile_definitions(CPRPC PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX CPRPC_APPLICATION_ID=${CPRPC_APPLICATION_ID}ULL)
    if(CPRPC_ENABLE_ARTWORK)
        target_compile_definitions(CPRPC PRIVATE CPRPC_ENABLE_ARTWORK=1)
    endif()
    # Produce a complete game-relative staging tree after a normal IDE build.
    set(CPRPC_PACKAGE_DIR "${CMAKE_BINARY_DIR}/package/$<CONFIG>")
    set_target_properties(CPRPC PROPERTIES PREFIX ""
        RUNTIME_OUTPUT_DIRECTORY "${CPRPC_PACKAGE_DIR}/red4ext/plugins/CPRPC")
    add_custom_command(TARGET CPRPC POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CPRPC_PACKAGE_DIR}/bin/x64"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${DISCORD_RUNTIME}" "${CPRPC_PACKAGE_DIR}/bin/x64/discord_partner_sdk.dll"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${DISCORD_NOTICES}" "${CPRPC_PACKAGE_DIR}/red4ext/plugins/CPRPC/Discord-License-Notices.txt"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/integration/m1arc/m1nsook.cprpc" "${CPRPC_PACKAGE_DIR}/red4ext/plugins/m1arc/mods/m1nsook.cprpc"
        VERBATIM)
    # Build All must refresh integration files even when the DLL is already up to date.
    add_custom_target(cprpc_package_manifest ALL
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/integration/m1arc/m1nsook.cprpc" "${CPRPC_PACKAGE_DIR}/red4ext/plugins/m1arc/mods/m1nsook.cprpc"
        DEPENDS CPRPC
        VERBATIM)
    message(STATUS "CPRPC: native plugin enabled; output: ${CMAKE_BINARY_DIR}/package/<config>")
    install(DIRECTORY integration/m1arc/m1nsook.cprpc DESTINATION red4ext/plugins/m1arc/mods)
    install(TARGETS CPRPC RUNTIME DESTINATION red4ext/plugins/CPRPC)
    install(FILES "${DISCORD_RUNTIME}" DESTINATION bin/x64)
    install(FILES "${DISCORD_NOTICES}" DESTINATION red4ext/plugins/CPRPC RENAME Discord-License-Notices.txt)
endif()
