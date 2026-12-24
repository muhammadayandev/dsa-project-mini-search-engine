cmake_minimum_required(VERSION 3.25)

project(MiniSearchEngine VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# On Windows this project is built with MSYS2 UCRT64 g++ only. Qt from MSYS2 is
# built with the same compiler, and mixing it with another one breaks linking.
if(WIN32 AND NOT (MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU"))
    message(FATAL_ERROR
        "Wrong compiler: ${CMAKE_CXX_COMPILER}\n"
        "Use C:/msys64/ucrt64/bin/g++.exe, for example with: cmake --preset debug")
endif()

# The desktop interface needs Qt 6.9 or newer (blended title bar). Without Qt the
# engine, the console app and their tests can still be built.
find_package(Qt6 6.9 COMPONENTS Widgets Test)
if(Qt6_FOUND)
    message(STATUS "Qt ${Qt6_VERSION} found: ${Qt6_DIR}")
else()
    message(WARNING "Qt 6.9 or newer not found: the desktop application is skipped")
endif()
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} (${CMAKE_CXX_COMPILER})")

# ---------------------------------------------------------------- engine library
add_library(engine STATIC
    src/DocumentManager.cpp
    src/FileManager.cpp
    src/HashTable.cpp
    src/HistoryStack.cpp
    src/MaxHeap.cpp
    src/PostingList.cpp
    src/SearchEngine.cpp
    src/TextProcessor.cpp
    src/Trie.cpp
)
target_include_directories(engine PUBLIC include)
target_compile_options(engine PRIVATE -Wall -Wextra)

# ------------------------------------------- original console app, for comparison
add_executable(search_engine_console src/main.cpp)
target_link_libraries(search_engine_console PRIVATE engine)

# ----------------------------------------------------------- desktop application
if(Qt6_FOUND)
    add_subdirectory(gui)
endif()

# ------------------------------------------------------------------------- tests
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
