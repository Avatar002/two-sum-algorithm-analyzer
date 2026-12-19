# Qt 6 desktop application (included from the top-level CMakeLists.txt)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Charts)
if(TWOSUM_BUILD_TESTS)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_library(twosum_gui STATIC
    src/gui/AppController.cpp
    src/gui/ArrayView.cpp
    src/gui/BenchmarkPage.cpp
    src/gui/BenchmarkTable.cpp
    src/gui/BenchmarkWorker.cpp
    src/gui/ChartFactory.cpp
    src/gui/ChartPanel.cpp
    src/gui/ComparisonPage.cpp
    src/gui/FlowchartWidget.cpp
    src/gui/IconFactory.cpp
    src/gui/MainWindow.cpp
    src/gui/OverviewPage.cpp
    src/gui/ReportGenerator.cpp
    src/gui/ReportsPage.cpp
    src/gui/Settings.cpp
    src/gui/SettingsPage.cpp
    src/gui/SolverPage.cpp
    src/gui/TestCasesPage.cpp
    src/gui/Theme.cpp
    src/gui/UiHelpers.cpp
)
target_include_directories(twosum_gui PUBLIC src/gui)
target_link_libraries(twosum_gui PUBLIC twosum_core Qt6::Widgets Qt6::Charts)

set(TWOSUM_RESOURCES resources/resources.qrc)
if(WIN32)
    list(APPEND TWOSUM_RESOURCES resources/app.rc)
endif()

add_executable(TwoSumAnalyzer WIN32 src/main.cpp ${TWOSUM_RESOURCES})
target_link_libraries(TwoSumAnalyzer PRIVATE twosum_gui)

if(WIN32)  # copy Qt dependencies next to each executable after every build
    get_target_property(_qmake_exe Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_exe}" DIRECTORY)
    find_program(TWOSUM_WINDEPLOYQT windeployqt HINTS "${_qt_bin_dir}")
    if(NOT TWOSUM_WINDEPLOYQT)
        message(WARNING "windeployqt not found; the executable will need Qt's bin directory on PATH.")
    endif()
endif()

function(twosum_deploy_qt_runtime target)
    if(WIN32 AND TWOSUM_WINDEPLOYQT)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${TWOSUM_WINDEPLOYQT}" --no-translations --no-system-d3d-compiler --compiler-runtime "$<TARGET_FILE:${target}>"
            COMMENT "Deploying Qt and compiler runtimes for ${target}")
    endif()
endfunction()

if(WIN32)
    twosum_deploy_qt_runtime(TwoSumAnalyzer)
endif()

if(TWOSUM_BUILD_TESTS AND EXISTS "${CMAKE_SOURCE_DIR}/tests/test_gui.cpp")
    add_executable(test_gui tests/test_gui.cpp resources/resources.qrc)
    target_link_libraries(test_gui PRIVATE twosum_gui Qt6::Test)
    add_test(NAME gui_smoke_tests COMMAND test_gui)
    if(WIN32)
        twosum_deploy_qt_runtime(test_gui)
    endif()
    if(NOT WIN32)  # headless Qt platform; on Windows the tests use the normal windowing platform
        set_tests_properties(gui_smoke_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
endif()
