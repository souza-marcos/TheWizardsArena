# Give this test its own copy of the assets so other tests can run alongside it.
file(REMOVE_RECURSE "${TEST_DIRECTORY}")
file(MAKE_DIRECTORY "${TEST_DIRECTORY}")
get_filename_component(binary_dir "${TEST_EXECUTABLE}" DIRECTORY)
get_filename_component(binary_name "${TEST_EXECUTABLE}" NAME)
file(COPY "${TEST_EXECUTABLE}" "${binary_dir}/Assets" DESTINATION "${TEST_DIRECTORY}")
file(WRITE "${TEST_DIRECTORY}/Assets/Levels/1.csv" "7,-1\n")
execute_process(
    COMMAND "${TEST_DIRECTORY}/${binary_name}" bad_level
    RESULT_VARIABLE status
)
file(REMOVE_RECURSE "${TEST_DIRECTORY}")
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "Invalid level recovery test failed: ${status}")
endif()
