add_executable(engine_tests test_main.cpp test_regression.cpp test_posting_list.cpp test_storage.cpp test_engine.cpp test_readonly.cpp)
target_link_libraries(engine_tests PRIVATE engine)
target_compile_options(engine_tests PRIVATE -Wall -Wextra)
target_compile_definitions(engine_tests PRIVATE TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

# Each group shows up as its own line in ctest
foreach(group regression posting_list documents storage engine readonly)
    add_test(NAME ${group} COMMAND engine_tests ${group})
    set_tests_properties(${group} PROPERTIES TIMEOUT 300)
endforeach()

if(TARGET gui)
    set(CMAKE_AUTOMOC ON)
    add_executable(engine_service_tests test_engine_service.cpp)
    target_link_libraries(engine_service_tests PRIVATE gui Qt6::Test)
    target_compile_definitions(engine_service_tests PRIVATE TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME engine_service COMMAND engine_service_tests)
    set_tests_properties(engine_service PROPERTIES TIMEOUT 900)

    add_executable(gui_tests test_gui.cpp)
    target_link_libraries(gui_tests PRIVATE gui Qt6::Test)
    target_compile_definitions(gui_tests PRIVATE TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME gui COMMAND gui_tests)
    # Without this, windows would flash up on the screen while the tests run
    set_tests_properties(gui PROPERTIES TIMEOUT 900 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
