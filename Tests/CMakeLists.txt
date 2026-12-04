add_executable(arena_unit_tests Unit.cpp)
target_link_libraries(arena_unit_tests PRIVATE arena_core)
foreach(case IN ITEMS normalize steering csv_valid csv_dimensions csv_cells csv_spawn)
    add_test(NAME arena.unit.${case} COMMAND arena_unit_tests ${case})
endforeach()

add_executable(arena_functional_tests Functional.cpp)
target_link_libraries(arena_functional_tests PRIVATE SDL2::SDL2main arena_core)
# Keep the same executable and asset layout as the game.
set_target_properties(arena_functional_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
add_dependencies(arena_functional_tests arena_assets)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/working/different")
foreach(case IN ITEMS startup startup_failure audio pause rounds defeat platforms sword goblin
                       actor_lifetime sprite_order)
    add_test(NAME arena.functional.${case} COMMAND arena_functional_tests ${case})
    set_tests_properties(arena.functional.${case} PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/working/different"
        TIMEOUT 20)
endforeach()

add_test(NAME arena.functional.bad_level
    COMMAND ${CMAKE_COMMAND}
        "-DTEST_EXECUTABLE=$<TARGET_FILE:arena_functional_tests>"
        "-DTEST_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/bad_level"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/BadLevel.cmake")
set_tests_properties(arena.functional.bad_level PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy" TIMEOUT 20)
