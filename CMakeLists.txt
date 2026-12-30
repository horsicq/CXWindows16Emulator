cmake_minimum_required(VERSION 3.21)
project(CXWindows16Emulator VERSION 0.1.0 LANGUAGES C)

include(CTest)
set(_cx_frontend_dir "${CMAKE_CURRENT_SOURCE_DIR}/dep/xxemul")
if(NOT EXISTS "${_cx_frontend_dir}/cmake/NativeFrontend.cmake")
    set(_cx_frontend_dir "${CMAKE_CURRENT_SOURCE_DIR}/../_mylibs/xxemul")
endif()
set(CX_EMULATOR_DIR "${_cx_frontend_dir}" CACHE PATH "Directory containing the shared CXEmulator front end")
unset(_cx_frontend_dir)
include("${CX_EMULATOR_DIR}/cmake/NativeFrontend.cmake")
cx_native_frontends(CXWindows16Emulator win16 win16 x86)
# win16_display.{c,h} now live in xxemul (src/sharedemulator/backends) so the
# universal CXEmulator and this thin target build from xxemul alone.
target_sources(CXWindows16Emulator_guest PRIVATE
    "${CX_EMULATOR_DIR}/src/sharedemulator/backends/win16_display.c")
target_include_directories(CXWindows16Emulator_guest PUBLIC
    "${CX_EMULATOR_DIR}/src/sharedemulator/backends")

include(GNUInstallDirs)
install(FILES
    "${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/NE/installer_ARC_v2.ds"
    "${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/NE/installer_InstallShield_3_SFX.ds"
    "${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/NE/installer_RED_WWF_In_Your_House.ds"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/xxdebugscript/debugscripts/NE")

set(CXWindows16Emulator_FIXTURE_DIR "" CACHE PATH "Directory containing the optional linked Win16 fixtures")
if(BUILD_TESTING AND CXWindows16Emulator_FIXTURE_DIR)
    if(TARGET CXWindows16Emulator)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        add_test(NAME CXWindows16Emulator.GuestFixtures COMMAND "${Python3_EXECUTABLE}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_fixtures.py" "$<TARGET_FILE:CXWindows16Emulator>"
            "${CXWindows16Emulator_FIXTURE_DIR}")
    endif()
    add_executable(CXWindows16EmulatorDisplayTests tests/test_display.c)
    target_compile_features(CXWindows16EmulatorDisplayTests PRIVATE c_std_11)
    target_link_libraries(CXWindows16EmulatorDisplayTests PRIVATE CXWindows16Emulator_guest)
    add_test(NAME CXWindows16Emulator.Display COMMAND CXWindows16EmulatorDisplayTests
        "${CXWindows16Emulator_FIXTURE_DIR}/messagebox_choice.exe"
        "${CXWindows16Emulator_FIXTURE_DIR}/resource_fixture.exe")
endif()

if(BUILD_TESTING)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND AND TARGET CXWindows16Emulator)
        add_test(NAME CXWindows16Emulator.X87Fixups COMMAND "${Python3_EXECUTABLE}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_x87.py" "$<TARGET_FILE:CXWindows16Emulator>")
    endif()
    find_program(WCL_EXECUTABLE wcl)
    if(WCL_EXECUTABLE)
        add_executable(CXWindows16EmulatorMenuTests tests/test_menus.c)
        target_compile_features(CXWindows16EmulatorMenuTests PRIVATE c_std_11)
        target_link_libraries(CXWindows16EmulatorMenuTests PRIVATE CXWindows16Emulator_guest)
        add_test(NAME CXWindows16Emulator.Menus COMMAND "${CMAKE_COMMAND}"
            "-DWCL=${WCL_EXECUTABLE}" "-DTEST=$<TARGET_FILE:CXWindows16EmulatorMenuTests>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_menus.cmake")
        add_test(NAME CXWindows16Emulator.GDI COMMAND "${CMAKE_COMMAND}"
            "-DWCL=${WCL_EXECUTABLE}" "-DEMU=$<TARGET_FILE:CXWindows16Emulator>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_gdi.cmake")
        add_test(NAME CXWindows16Emulator.FloatModels COMMAND "${CMAKE_COMMAND}"
            "-DWCL=${WCL_EXECUTABLE}" "-DEMU=$<TARGET_FILE:CXWindows16Emulator>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_float.cmake")
        add_test(NAME CXWindows16Emulator.User COMMAND "${CMAKE_COMMAND}"
            "-DWCL=${WCL_EXECUTABLE}" "-DEMU=$<TARGET_FILE:CXWindows16Emulator>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_user.cmake")
    endif()
endif()
