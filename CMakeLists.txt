cmake_minimum_required(VERSION 3.21)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(FitnessBuddy VERSION 1.0.0 DESCRIPTION "Fitness and diet management" LANGUAGES CXX)

option(FITNESSBUDDY_BUILD_APP   "Build the desktop application" ON)
option(FITNESSBUDDY_BUILD_TESTS "Build the automated tests"     ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(FB_QT_COMPONENTS Sql)
if(FITNESSBUDDY_BUILD_APP OR FITNESSBUDDY_BUILD_TESTS)
    list(APPEND FB_QT_COMPONENTS Widgets Svg)
endif()
find_package(Qt6 6.2 REQUIRED COMPONENTS Core ${FB_QT_COMPONENTS})
if(FITNESSBUDDY_BUILD_TESTS)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Test)
endif()

# ---------------------------------------------------------------------------
# Warnings
# ---------------------------------------------------------------------------
function(fb_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# fb_core: everything below the UI (database, repositories, services, maths).
# Depends only on QtCore + QtSql so it can be tested headless.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE FB_CORE_SOURCES CONFIGURE_DEPENDS
    src/core/*.cpp src/core/*.h
    src/repo/*.cpp src/repo/*.h
    src/services/*.cpp src/services/*.h)

add_library(fb_core STATIC ${FB_CORE_SOURCES})
target_include_directories(fb_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(fb_core PUBLIC Qt6::Core Qt6::Sql)
fb_enable_warnings(fb_core)

# ---------------------------------------------------------------------------
# fb_ui: theme, reusable components and all feature modules (.h/.cpp/.ui).
# ---------------------------------------------------------------------------
if(FITNESSBUDDY_BUILD_APP OR FITNESSBUDDY_BUILD_TESTS)
    file(GLOB_RECURSE FB_UI_SOURCES CONFIGURE_DEPENDS
        src/ui/*.cpp src/ui/*.h
        src/modules/*.cpp src/modules/*.h src/modules/*.ui)

    # .ui files are compiled explicitly (not via AUTOUIC's include scanning, which
    # misses files added after the first configure). Headers land in the build dir.
    file(GLOB_RECURSE FB_UI_FORMS CONFIGURE_DEPENDS src/modules/*.ui)
    list(FILTER FB_UI_SOURCES EXCLUDE REGEX "\\.ui$")
    qt_wrap_ui(FB_UI_FORM_HEADERS ${FB_UI_FORMS})

    add_library(fb_ui STATIC ${FB_UI_SOURCES} ${FB_UI_FORM_HEADERS})
    set_target_properties(fb_ui PROPERTIES AUTOUIC OFF)
    target_include_directories(fb_ui PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
    target_include_directories(fb_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(fb_ui PUBLIC fb_core Qt6::Widgets Qt6::Svg)
    fb_enable_warnings(fb_ui)
endif()

# ---------------------------------------------------------------------------
# The application
# ---------------------------------------------------------------------------
if(FITNESSBUDDY_BUILD_APP)
    add_executable(FitnessBuddy WIN32 MACOSX_BUNDLE src/main.cpp)
    target_link_libraries(FitnessBuddy PRIVATE fb_ui)
    target_compile_definitions(FitnessBuddy PRIVATE FB_VERSION="${PROJECT_VERSION}")
    fb_enable_warnings(FitnessBuddy)

    set_target_properties(FitnessBuddy PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "FitnessBuddy"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.fitnessbuddy.app"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "FitnessBuddy")

    # Optional helper:  cmake --build <dir> --target deploy
    # Copies the Qt runtime (including the SQLite driver plugin) next to the app.
    get_target_property(_qmake_exe Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_exe}" DIRECTORY)
    if(WIN32)
        find_program(FB_DEPLOY_TOOL windeployqt HINTS "${_qt_bin_dir}")
        if(FB_DEPLOY_TOOL)
            add_custom_target(deploy
                COMMAND "${FB_DEPLOY_TOOL}" --no-translations "$<TARGET_FILE:FitnessBuddy>"
                DEPENDS FitnessBuddy COMMENT "Running windeployqt")
        endif()
    elseif(APPLE)
        find_program(FB_DEPLOY_TOOL macdeployqt HINTS "${_qt_bin_dir}")
        if(FB_DEPLOY_TOOL)
            add_custom_target(deploy
                COMMAND "${FB_DEPLOY_TOOL}" "$<TARGET_BUNDLE_DIR:FitnessBuddy>"
                DEPENDS FitnessBuddy COMMENT "Running macdeployqt")
        endif()
    endif()

    install(TARGETS FitnessBuddy
        RUNTIME DESTINATION bin
        BUNDLE DESTINATION .)
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(FITNESSBUDDY_BUILD_TESTS)
    enable_testing()

    add_executable(tst_core tests/tst_core.cpp)
    target_link_libraries(tst_core PRIVATE fb_core Qt6::Test)
    add_test(NAME core COMMAND tst_core)

    if(TARGET fb_ui)
        add_executable(tst_ui tests/tst_ui.cpp)
        target_link_libraries(tst_ui PRIVATE fb_ui Qt6::Test)
        add_test(NAME ui COMMAND tst_ui)
        set_tests_properties(ui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
endif()
