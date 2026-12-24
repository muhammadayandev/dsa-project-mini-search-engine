set(CMAKE_AUTOMOC ON)

# Everything except main.cpp, so the tests can use it too
add_library(gui STATIC
    AppSettings.cpp
    AppSettings.h
    MainWindow.cpp
    MainWindow.h
    pages/HistoryPage.cpp
    pages/HistoryPage.h
    pages/HomePage.cpp
    pages/HomePage.h
    pages/LibraryPage.cpp
    pages/LibraryPage.h
    pages/ResultsPage.cpp
    pages/ResultsPage.h
    pages/ScrollPage.cpp
    pages/ScrollPage.h
    pages/SectionPage.cpp
    pages/SectionPage.h
    pages/SettingsPage.cpp
    pages/SettingsPage.h
    pages/StatisticsPage.cpp
    pages/StatisticsPage.h
    platform/FileActions.cpp
    platform/FileActions.h
    platform/WindowFrame.cpp
    platform/WindowFrame.h
    service/DisplayText.cpp
    service/DisplayText.h
    service/EngineService.cpp
    service/EngineService.h
    service/EngineTypes.h
    service/TextMarks.cpp
    service/TextMarks.h
    theme/Icons.cpp
    theme/Icons.h
    theme/Motion.cpp
    theme/Motion.h
    theme/Theme.cpp
    theme/Theme.h
    theme/Type.cpp
    theme/Type.h
    widgets/BarChart.cpp
    widgets/BarChart.h
    widgets/Button.cpp
    widgets/Button.h
    widgets/ChoiceButton.cpp
    widgets/ChoiceButton.h
    widgets/DocumentList.cpp
    widgets/DocumentList.h
    widgets/DocumentShelf.cpp
    widgets/DocumentShelf.h
    widgets/DropOverlay.cpp
    widgets/DropOverlay.h
    widgets/HistoryList.cpp
    widgets/HistoryList.h
    widgets/Label.cpp
    widgets/Label.h
    widgets/MarkedText.cpp
    widgets/MarkedText.h
    widgets/Notice.cpp
    widgets/Notice.h
    widgets/PageStack.cpp
    widgets/PageStack.h
    widgets/Painting.cpp
    widgets/Painting.h
    widgets/PreviewPane.cpp
    widgets/PreviewPane.h
    widgets/Progress.cpp
    widgets/Progress.h
    widgets/QueryText.cpp
    widgets/QueryText.h
    widgets/ResultsList.cpp
    widgets/ResultsList.h
    widgets/RowList.cpp
    widgets/RowList.h
    widgets/SearchField.cpp
    widgets/SearchField.h
    widgets/SegmentedControl.cpp
    widgets/SegmentedControl.h
    widgets/Sidebar.cpp
    widgets/Sidebar.h
    widgets/SuggestionList.cpp
    widgets/SuggestionList.h
    widgets/Switch.cpp
    widgets/Switch.h
    widgets/TextField.cpp
    widgets/TextField.h
    widgets/TitleBar.cpp
    widgets/TitleBar.h
    widgets/Toast.cpp
    widgets/Toast.h
)
target_link_libraries(gui PUBLIC engine Qt6::Widgets)
target_compile_options(gui PRIVATE -Wall -Wextra)

qt_add_executable(MiniSearchEngine WIN32 main.cpp SelfCheck.cpp SelfCheck.h)
target_link_libraries(MiniSearchEngine PRIVATE gui)
target_compile_options(MiniSearchEngine PRIVATE -Wall -Wextra)
target_compile_definitions(MiniSearchEngine PRIVATE
    MSE_VERSION="${PROJECT_VERSION}"
)

# While developing, the program opens the project's own data. The path is kept beside the
# program instead of inside it, so the packaged program does not contain it.
file(GENERATE OUTPUT "$<TARGET_FILE_DIR:MiniSearchEngine>/project-data.txt" CONTENT "${PROJECT_SOURCE_DIR}/data")

if(WIN32)
    # Icon and version details
    enable_language(RC)
    configure_file(resources/app.rc.in app.rc @ONLY)
    target_sources(MiniSearchEngine PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
    target_link_libraries(MiniSearchEngine PRIVATE psapi)

    # cmake --build --preset release --target portable
    get_filename_component(compiler_folder "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(msys_folder "${compiler_folder}/../.." ABSOLUTE)
    set(MSE_LIBRARY_FOLDERS "${compiler_folder}" CACHE STRING "Where the libraries of the compiler and Qt are")
    set(MSE_LAUNCHER "" CACHE STRING "Program that starts the packaged program, for testing on another system")
    add_custom_target(portable
        COMMAND "${CMAKE_COMMAND}"
            "-DVERSION=${PROJECT_VERSION}"
            "-DQT_VERSION=${Qt6_VERSION}"
            "-DPROGRAM=$<TARGET_FILE:MiniSearchEngine>"
            "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DOUTPUT=${PROJECT_BINARY_DIR}/portable"
            "-DREPORT=${PROJECT_SOURCE_DIR}/release-check"
            "-DPLUGINS=${QT6_INSTALL_PREFIX}/${QT6_INSTALL_PLUGINS}"
            "-DLIBRARY_FOLDERS=${MSE_LIBRARY_FOLDERS}"
            "-DMSYS=${msys_folder}"
            "-DPACMAN=${msys_folder}/var/lib/pacman/local"
            "-DOBJDUMP=${CMAKE_OBJDUMP}"
            "-DSTRIP=${CMAKE_STRIP}"
            "-DLAUNCHER=${MSE_LAUNCHER}"
            -P "${PROJECT_SOURCE_DIR}/cmake/Package.cmake"
        DEPENDS MiniSearchEngine
        USES_TERMINAL
        VERBATIM
    )
endif()

# Inter is built into the program, so it looks the same on every PC.
# Licence: resources/fonts/Inter-LICENSE.txt (SIL Open Font License 1.1)
qt_add_resources(gui fonts
    PREFIX "/fonts"
    BASE "resources/fonts"
    FILES
        resources/fonts/Inter-Regular.ttf
        resources/fonts/Inter-Medium.ttf
        resources/fonts/Inter-SemiBold.ttf
        resources/fonts/Inter-LICENSE.txt
)
