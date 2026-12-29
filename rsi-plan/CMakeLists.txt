cmake_minimum_required(VERSION 3.16)
project(rsi-plan VERSION 0.30.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_library(rsi_plan_lib STATIC
    src/search.cpp
    src/lexer.cpp
    src/parser.cpp
    src/resource_guard.cpp
    src/invariants.cpp
    src/grounder.cpp
    src/h2_mutexes.cpp
    src/fdr.cpp
    src/successor_generator.cpp
    src/heuristic.cpp
    src/cea_heuristic.cpp
    src/landmarks.cpp
    src/symmetry.cpp
    src/agenda.cpp
    src/lifted.cpp
    src/bfws.cpp
    src/nogoods.cpp
    src/potential_deadends.cpp
    src/acyclic_deadends.cpp
    src/freeze_deadends.cpp
    src/por_oneshot.cpp
    src/orbit_symmetry.cpp
    src/red_black.cpp
    src/decoupled.cpp)
target_include_directories(rsi_plan_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(rsi_plan_lib PUBLIC -O3 -Wall -Wextra)

add_executable(rsi-plan src/main.cpp)
target_link_libraries(rsi-plan PRIVATE rsi_plan_lib)

enable_testing()
function(planner_test name source)
    add_executable(${name} "${source}")
    target_link_libraries(${name} PRIVATE rsi_plan_lib)
    add_test(NAME ${name} COMMAND ${name})
endfunction()
planner_test(test_planner tests/test_planner.cpp)
planner_test(test_probes tests/test_probes.cpp)
planner_test(test_agenda tests/test_agenda.cpp)
planner_test(test_lifted tests/test_lifted.cpp)
planner_test(test_bfws tests/test_bfws.cpp)
planner_test(test_red_black tests/test_red_black.cpp)
planner_test(test_decoupled tests/test_decoupled.cpp)
planner_test(test_v15_features tests/test_v15_features.cpp)
planner_test(test_v16_features tests/test_v16_features.cpp)
planner_test(test_v17_features tests/test_v17_features.cpp)
planner_test(test_v18_features tests/test_v18_features.cpp)
planner_test(test_v19_features tests/test_v19_features.cpp)
planner_test(test_v20_features tests/test_v20_features.cpp)
planner_test(test_v21_features tests/test_v21_features.cpp)
planner_test(test_continuation tests/test_continuation.cpp)
planner_test(test_v22_features tests/test_v22_features.cpp)
planner_test(test_v23_features tests/test_v23_features.cpp)
planner_test(test_v24_features tests/test_v24_features.cpp)
planner_test(test_v25_features tests/test_v25_features.cpp)
planner_test(test_v26_ground tests/test_v26_ground.cpp)
planner_test(test_v26_lifted tests/test_v26_lifted.cpp)
planner_test(test_v26_por_deadends tests/test_v26_por_deadends.cpp)
planner_test(test_v26_search tests/test_v26_search.cpp)
planner_test(test_v27_portfolio tests/test_v27_portfolio.cpp)
planner_test(test_v27_bfws_nogoods tests/test_v27_bfws_nogoods.cpp)
planner_test(test_v27_lifted tests/test_v27_lifted.cpp)
planner_test(test_v27_heur_deadends tests/test_v27_heur_deadends.cpp)
planner_test(test_v27_agenda tests/test_v27_agenda.cpp)
planner_test(test_v28_agenda tests/test_v28_agenda.cpp)
planner_test(test_v28_split_h2 tests/test_v28_split_h2.cpp)
planner_test(test_v28_pot_flow tests/test_v28_pot_flow.cpp)
planner_test(test_v28_plateau_mem tests/test_v28_plateau_mem.cpp)
planner_test(test_v28_lifted tests/test_v28_lifted.cpp)
planner_test(test_v29_agenda tests/test_v29_agenda.cpp)
planner_test(test_v29_decoupled tests/test_v29_decoupled.cpp)
planner_test(test_v29_pot_cover tests/test_v29_pot_cover.cpp)
planner_test(test_v29_search tests/test_v29_search.cpp)
planner_test(test_v29_lifted tests/test_v29_lifted.cpp)
planner_test(test_v30_ground_h2 tests/test_v30_ground_h2.cpp)
planner_test(test_v30_pot_cover tests/test_v30_pot_cover.cpp)
planner_test(test_v30_lifted_graph tests/test_v30_lifted_graph.cpp)
planner_test(test_v30_agenda_tier tests/test_v30_agenda_tier.cpp)
planner_test(test_v30_bfws_sched tests/test_v30_bfws_sched.cpp)
