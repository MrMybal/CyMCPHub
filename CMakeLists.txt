# SPDX-FileCopyrightText: 2026 Cyberalien
# SPDX-License-Identifier: GPL-3.0-only

cmake_minimum_required(VERSION 3.24)
project(CyMCPHub VERSION 0.3.6 LANGUAGES CXX)
set(CYMCP_HUB_TEST_VERSION "" CACHE STRING "Override application version for a local update rehearsal")
if(CYMCP_HUB_TEST_VERSION)
    set(PROJECT_VERSION "${CYMCP_HUB_TEST_VERSION}")
endif()

if(NOT WIN32 AND NOT APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "CyMCPHub targets Windows, Linux and macOS.")
endif()

include(FetchContent)
find_package(Git REQUIRED)
if(APPLE)
    include(CheckCXXSourceCompiles)
    set(thread_check "#include <thread>\nint main() { std::jthread worker([](std::stop_token) {}); }")
    set(CMAKE_REQUIRED_FLAGS "-std=c++20")
    check_cxx_source_compiles("${thread_check}" CYMCP_HAS_JTHREAD)
    if(NOT CYMCP_HAS_JTHREAD)
        string(APPEND CMAKE_REQUIRED_FLAGS " -fexperimental-library")
        check_cxx_source_compiles("${thread_check}" CYMCP_HAS_EXPERIMENTAL_JTHREAD)
        if(NOT CYMCP_HAS_EXPERIMENTAL_JTHREAD)
            message(FATAL_ERROR "Use a recent Xcode toolchain with std::jthread support.")
        endif()
        add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-fexperimental-library>")
        add_link_options("$<$<LINK_LANGUAGE:CXX>:-fexperimental-library>")
    endif()
    unset(CMAKE_REQUIRED_FLAGS)
endif()
set(CYUI_MODULES DocumentViews)
set(CYUI_BUILD_DEMO OFF CACHE BOOL "")
set(CYUI_BUILD_AUDIO OFF CACHE BOOL "")
set(CYUI_BUILD_GALLERY OFF CACHE BOOL "")
set(CYMCP_BUILD_AI ON)
set(CYMCP_BUILD_CHAT_UI ON)
set(CYMCP_BUILD_LOCAL OFF CACHE BOOL "")
set(CYMCP_BUILD_TESTS OFF CACHE BOOL "")
set(CYMCP_BUILD_EXAMPLES OFF CACHE BOOL "")
option(CYMCP_BUILD_CODE_MODE "Build the embedded Code Mode used by CyMCPHub by default" ON)

FetchContent_Declare(CyUI GIT_REPOSITORY https://github.com/MrMybal/CyUI.git
    GIT_TAG 1e9ed1f5fb6981fb54644184766c44a3cb93691e)
# 0.8.0, including the upstream HTTP idle-timeout fix for parallel requests.
set(cymcpsdk_revision 721df76c33e49d7d7b05bb55dc388e2b2207184b)
set(cymcpsdk_repository https://github.com/MrMybal/CyMCPSDK.git)
get_filename_component(cymcpsdk_local_repository "${CMAKE_CURRENT_SOURCE_DIR}/../CyMCPSDK" ABSOLUTE)
if(EXISTS "${cymcpsdk_local_repository}/.git")
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${cymcpsdk_local_repository}"
        cat-file -e "${cymcpsdk_revision}^{commit}"
        RESULT_VARIABLE cymcpsdk_local_revision OUTPUT_QUIET ERROR_QUIET)
    if(cymcpsdk_local_revision EQUAL 0)
        if(WIN32)
            set(cymcpsdk_repository "file:///${cymcpsdk_local_repository}")
        else()
            set(cymcpsdk_repository "file://${cymcpsdk_local_repository}")
        endif()
    endif()
endif()
FetchContent_Declare(CyMCPSDK GIT_REPOSITORY "${cymcpsdk_repository}"
    GIT_TAG "${cymcpsdk_revision}"
    PATCH_COMMAND ${CMAKE_COMMAND} "-DSDK_SOURCE=<SOURCE_DIR>" "-DGIT=${GIT_EXECUTABLE}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch-sdk.cmake")
FetchContent_Declare(tomlplusplus GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG 30172438cee64926dc41fdd9c11fb3ba5b2ba9de)
FetchContent_MakeAvailable(CyUI CyMCPSDK tomlplusplus)

add_library(hub_catalog STATIC src/tool_access.cpp src/catalog.cpp src/sdk_scan.cpp src/mcp_actions.cpp src/journal.cpp src/app_settings.cpp
    src/hub_service.cpp src/resident_service.cpp src/skills.cpp src/platform_common.cpp src/cyinstaller.cpp)
target_compile_definitions(hub_catalog PUBLIC CYMCP_HUB_VERSION="${PROJECT_VERSION}")
target_link_libraries(hub_catalog PUBLIC CyMCP::MCP CyMCP::Insight PRIVATE tomlplusplus::tomlplusplus)
if(CYMCP_BUILD_CODE_MODE)
    target_link_libraries(hub_catalog PUBLIC CyMCP::CodeMode)
endif()
if(WIN32)
    target_sources(hub_catalog PRIVATE src/windows_inventory.cpp)
    target_link_libraries(hub_catalog PRIVATE iphlpapi ws2_32 wbemuuid ole32 oleaut32 shell32 advapi32 crypt32)
else()
    target_sources(hub_catalog PRIVATE src/posix_inventory.cpp)
endif()

add_executable(CyMCPHubMcp src/mcp_main.cpp)
target_link_libraries(CyMCPHubMcp PRIVATE hub_catalog)

# The default documentation index is relative to each executable, never its cwd.
# Keep the build tree usable as well as installed and moved portable copies.
add_custom_target(hub_runtime_documentation
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/Documentation"
        "$<TARGET_FILE_DIR:CyMCPHubMcp>/Documentation"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/examples"
        "$<TARGET_FILE_DIR:CyMCPHubMcp>/examples"
    VERBATIM)
add_dependencies(CyMCPHubMcp hub_runtime_documentation)

set(imgui_dir "${cyui_SOURCE_DIR}/third_party/imgui")
set(branding_dir "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding")
add_executable(CyMCPHub WIN32 MACOSX_BUNDLE src/ui.cpp src/ui_kit.cpp src/action_panel.cpp src/assistant_panel.cpp
    src/skill_panel.cpp src/update_panel.cpp)
target_link_libraries(CyMCPHub PRIVATE hub_catalog CyUI::Core CyUI::DocumentViews CyMCP::ChatUI)
add_dependencies(CyMCPHub hub_runtime_documentation)
if(WIN32)
    enable_language(RC)
    configure_file(packaging/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/version.rc" @ONLY)
    target_sources(CyMCPHub PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
    target_sources(CyMCPHubMcp PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
    configure_file(packaging/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/version.rc" @ONLY)
    target_sources(CyMCPHub PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
    target_sources(CyMCPHubMcp PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
    target_sources(CyMCPHub PRIVATE src/ui_main.cpp src/window_chrome.cpp src/autostart_windows.cpp src/app_icon.rc
        "${imgui_dir}/backends/imgui_impl_win32.cpp" "${imgui_dir}/backends/imgui_impl_dx11.cpp")
    target_include_directories(CyMCPHub PRIVATE "${imgui_dir}/backends" "${branding_dir}")
    set_source_files_properties(src/app_icon.rc PROPERTIES OBJECT_DEPENDS "${branding_dir}/cymcphub.ico")
    target_link_libraries(CyMCPHub PRIVATE d3d11 dxgi d3dcompiler dwmapi shell32)
else()
    set(SDL_SHARED OFF)
    set(SDL_STATIC ON)
    set(SDL_TESTS OFF)
    set(SDL_TEST_LIBRARY OFF)
    set(SDL_EXAMPLES OFF)
    FetchContent_Declare(SDL3 GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG 683181b47cfabd293e3ea409f838915b8297a4fd)
    FetchContent_MakeAvailable(SDL3)
    set(sdl_backends "${cyui_SOURCE_DIR}/third_party/imgui-sdl3")
    target_sources(CyMCPHub PRIVATE src/ui_sdl.cpp src/autostart_posix.cpp
        "${sdl_backends}/imgui_impl_sdl3.cpp" "${sdl_backends}/imgui_impl_sdlrenderer3.cpp")
    target_include_directories(CyMCPHub PRIVATE "${sdl_backends}")
    target_link_libraries(CyMCPHub PRIVATE SDL3::SDL3-static)
    set(app_icon_png "${CMAKE_CURRENT_SOURCE_DIR}/.CyDocBuild/assets/cymcphub-logo.png")
    if(APPLE)
        set(app_icon_icns "${branding_dir}/cymcphub.icns")
        set_source_files_properties("${app_icon_png}" "${app_icon_icns}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
        target_sources(CyMCPHub PRIVATE "${app_icon_png}" "${app_icon_icns}")
        set_target_properties(CyMCPHub PROPERTIES MACOSX_BUNDLE_GUI_IDENTIFIER com.cyberalien.cymcphub
            MACOSX_BUNDLE_BUNDLE_NAME CyMCPHub MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}" MACOSX_BUNDLE_ICON_FILE cymcphub.icns)
        add_dependencies(CyMCPHub CyMCPHubMcp)
        add_custom_command(TARGET CyMCPHub POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:CyMCPHubMcp>" "$<TARGET_FILE_DIR:CyMCPHub>/CyMCPHubMcp")
    else()
        set_property(TARGET CyMCPHub APPEND PROPERTY LINK_DEPENDS "${app_icon_png}")
        add_custom_command(TARGET CyMCPHub POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${app_icon_png}" "$<TARGET_FILE_DIR:CyMCPHub>/cymcphub-logo.png")
        install(FILES "${app_icon_png}" DESTINATION . COMPONENT Hub)
    endif()
endif()

foreach(target hub_catalog CyMCPHub CyMCPHubMcp)
    target_compile_features(${target} PRIVATE cxx_std_20)
    if(WIN32)
        target_compile_definitions(${target} PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    if(MSVC)
        target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/W4;/permissive->")
    endif()
endforeach()

foreach(target CyMCPHub CyMCPHubMcp)
    cymcp_insight_application(${target})
endforeach()
if(CYMCP_ENABLE_INSIGHT)
    if(APPLE)
        set(insight_runtime_destination CyMCPHub.app/Contents/MacOS)
    else()
        set(insight_runtime_destination .)
    endif()
    install(FILES "$<TARGET_FILE:CyInsightLib::CyInsightLib>" DESTINATION ${insight_runtime_destination} COMPONENT Hub)
    install(FILES "${cymcpsdk_SOURCE_DIR}/third_party/cyinsightlib/LICENSE" DESTINATION licenses
        RENAME CyInsightLib-MIT.txt COMPONENT Hub)
endif()
if(CYMCP_BUILD_CODE_MODE)
    get_target_property(quickjs_sources cymcp_js_engine SOURCES)
    list(GET quickjs_sources 0 quickjs_first_source)
    get_filename_component(quickjs_source_directory "${quickjs_first_source}" DIRECTORY)
    install(FILES "${quickjs_source_directory}/LICENSE" DESTINATION licenses RENAME QuickJS-NG-MIT.txt COMPONENT Hub)
endif()

add_custom_command(TARGET CyMCPHub POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CyMCPHub>/licenses"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cyui_SOURCE_DIR}/LICENSE"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/CyUI.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${imgui_dir}/LICENSE.txt"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/Dear-ImGui.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cyui_SOURCE_DIR}/third_party/jetbrains-mono/OFL.txt"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/JetBrains-Mono.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cyui_SOURCE_DIR}/third_party/md4c/LICENSE.md"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/MD4C.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cyui_SOURCE_DIR}/third_party/lexilla/License.txt"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/Lexilla.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cyui_SOURCE_DIR}/third_party/scintilla/License.txt"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/Scintilla.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cymcpsdk_SOURCE_DIR}/LICENSE"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/CyMCPSDK.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cymcpsdk_SOURCE_DIR}/third_party/nlohmann/LICENSE.MIT"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/nlohmann-json.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cymcpsdk_SOURCE_DIR}/third_party/httplib/LICENSE"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/cpp-httplib.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cymcpsdk_SOURCE_DIR}/third_party/picosha2/LICENSE"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/PicoSHA2.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cymcpsdk_SOURCE_DIR}/third_party/curl/COPYING"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/curl.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${tomlplusplus_SOURCE_DIR}/LICENSE"
        "$<TARGET_FILE_DIR:CyMCPHub>/licenses/tomlplusplus.txt")

if(NOT WIN32)
    add_custom_command(TARGET CyMCPHub POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${sdl3_SOURCE_DIR}/LICENSE.txt" "$<TARGET_FILE_DIR:CyMCPHub>/licenses/SDL.txt")
endif()

install(TARGETS CyMCPHub RUNTIME DESTINATION . COMPONENT Hub BUNDLE DESTINATION . COMPONENT Hub)
if(APPLE)
    install(TARGETS CyMCPHubMcp RUNTIME DESTINATION CyMCPHub.app/Contents/MacOS COMPONENT Hub)
else()
    install(TARGETS CyMCPHubMcp RUNTIME DESTINATION . COMPONENT Hub)
    install(DIRECTORY "$<TARGET_FILE_DIR:CyMCPHub>/licenses" DESTINATION . COMPONENT Hub)
endif()
install(FILES LICENSE CHANGELOG.md README.md README.fr.md BUILD.md VERSION.md VERSION.fr.md DESTINATION . COMPONENT Hub)
install(DIRECTORY Documentation DESTINATION . COMPONENT Hub)
install(DIRECTORY examples DESTINATION . COMPONENT Hub)
if(APPLE)
    install(DIRECTORY Documentation examples DESTINATION CyMCPHub.app/Contents/MacOS COMPONENT Hub)
endif()
install(DIRECTORY .cyinstaller/licenses/ DESTINATION licenses/CyInstaller COMPONENT Hub)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/.CyDocBuild/assets/cymcphub-logo.png" DESTINATION assets COMPONENT Hub)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/.CyDocBuild/assets/cymcphub-logo.png" DESTINATION assets COMPONENT Hub)
install(FILES "${branding_dir}/cymcphub.ico" DESTINATION assets COMPONENT Hub)

include(CTest)
if(BUILD_TESTING)
    add_executable(CyMCPHubGatewayTest tests/gateway_check.cpp)
    target_include_directories(CyMCPHubGatewayTest PRIVATE src)
    target_link_libraries(CyMCPHubGatewayTest PRIVATE hub_catalog)
    if(CYMCP_ENABLE_INSIGHT)
        target_link_libraries(CyMCPHubGatewayTest PRIVATE CyInsightLib::Trace)
    endif()
    target_compile_features(CyMCPHubGatewayTest PRIVATE cxx_std_20)
    add_test(NAME gateway_check COMMAND CyMCPHubGatewayTest)
    set_tests_properties(gateway_check PROPERTIES TIMEOUT 45)
    add_executable(CyMCPHubInstallerTest tests/cyinstaller_check.cpp)
    target_include_directories(CyMCPHubInstallerTest PRIVATE src)
    target_link_libraries(CyMCPHubInstallerTest PRIVATE hub_catalog)
    target_compile_features(CyMCPHubInstallerTest PRIVATE cxx_std_20)
    add_test(NAME cyinstaller_check COMMAND CyMCPHubInstallerTest)
    add_executable(CyMCPHubSettingsTest tests/settings_check.cpp)
    target_include_directories(CyMCPHubSettingsTest PRIVATE src)
    target_link_libraries(CyMCPHubSettingsTest PRIVATE hub_catalog)
    target_compile_features(CyMCPHubSettingsTest PRIVATE cxx_std_20)
    if(WIN32)
        target_compile_definitions(CyMCPHubSettingsTest PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    add_test(NAME settings_check COMMAND CyMCPHubSettingsTest)
    add_executable(CyMCPHubResidentTest tests/resident_mcp_check.cpp)
    target_include_directories(CyMCPHubResidentTest PRIVATE src)
    target_link_libraries(CyMCPHubResidentTest PRIVATE hub_catalog)
    target_compile_features(CyMCPHubResidentTest PRIVATE cxx_std_20)
    add_test(NAME resident_mcp_check COMMAND CyMCPHubResidentTest "$<TARGET_FILE:CyMCPHubMcp>")
    set_tests_properties(resident_mcp_check PROPERTIES TIMEOUT 90)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        set(gateway_stdio_options)
        if(CYMCP_BUILD_CODE_MODE)
            list(APPEND gateway_stdio_options --code-mode)
        endif()
        add_test(NAME gateway_stdio COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_stdio.py"
            "$<TARGET_FILE:CyMCPHubMcp>" ${gateway_stdio_options})
        set_tests_properties(gateway_stdio PROPERTIES TIMEOUT 60)
        add_test(NAME http_compatibility COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/http_compatibility.py"
            "$<TARGET_FILE:CyMCPHubMcp>")
        set_tests_properties(http_compatibility PROPERTIES TIMEOUT 75)
    endif()
endif()
