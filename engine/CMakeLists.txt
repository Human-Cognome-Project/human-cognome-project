cmake_minimum_required(VERSION 3.20)
project(engine_workspace LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)
include(src/assembly/active_assembly.cmake)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(FindTaichiEngine)

# Engine plumbing only: instance lifetime, kernel compile/launch, and bulk
# host transfer. Nothing here decides what is computed.
add_library(engine_support STATIC
    src/engine/runtime.cpp
    src/engine/precision.cpp
    src/engine/record_map.cpp
    src/engine/transfer.cpp
    src/engine/device.cpp)
target_include_directories(engine_support PUBLIC src)
target_link_libraries(engine_support PUBLIC engine::taichi)
# Engine headers are noisy under -Wall; keep this workspace's sources strict.
target_compile_options(engine_support PRIVATE -Wall -Wextra -Wno-unused-parameter)

# The field model: one law, the tick that runs it, and the state it runs on.
# A separate target, linking the engine rather than living inside it.
add_library(field_core STATIC src/field/field.cpp src/field/activity.cpp
    src/field/numerical_kernels.cpp src/field/composed_kernels.cpp
    src/field/native_selection.cpp
  src/field/tick_execution.cpp
    src/field/placement.cpp
    src/field/admission_contacts.cpp
    src/field/prepared_capacity.cpp src/field/prepared_storage.cpp
    src/field/prepared_update.cpp src/field/prepared_geometry.cpp
    src/field/centroid_cascade.cpp src/field/live_hierarchy.cpp)
target_include_directories(field_core PUBLIC src)
target_link_libraries(field_core PUBLIC engine_support)
target_compile_options(field_core PRIVATE -Wall -Wextra -Wno-unused-parameter)

# Fixed-study host preparation/control, separate from the field kernels.
add_library(study_assembly STATIC src/assembly/study.cpp)
target_include_directories(study_assembly PUBLIC src)
target_link_libraries(study_assembly PUBLIC field_core)
target_compile_options(study_assembly PRIVATE -Wall -Wextra -Wno-unused-parameter)

add_library(composed_snode STATIC EXCLUDE_FROM_ALL src/assembly/composed_snode.cpp)
target_link_libraries(composed_snode PUBLIC active_assembly field_core)
target_compile_options(composed_snode PRIVATE -Wall -Wextra -Werror -ffp-contract=off)

add_library(active_workbench STATIC src/assembly/active_session.cpp)
add_library(exchange_coordination STATIC src/assembly/exchange_bindings.cpp
    src/assembly/exchange_coordinator.cpp src/assembly/exchange_owner.cpp
    src/assembly/owner_storage.cpp)
target_link_libraries(exchange_coordination PUBLIC field_core membership_fields)
target_compile_options(exchange_coordination PRIVATE -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(active_workbench PUBLIC active_assembly study_assembly)
target_compile_options(active_workbench PRIVATE -Wall -Wextra -Wno-unused-parameter)

# Private structural preparation only; retained native commit is a later slice.
add_library(structural_admission_plan STATIC src/assembly/structural_admission_plan.cpp)
target_link_libraries(structural_admission_plan PUBLIC active_assembly field_core)
target_compile_options(structural_admission_plan PRIVATE -Wall -Wextra -Werror)
add_executable(structural_admission_plan_test tests/structural_admission_plan_test.cpp)
target_link_libraries(structural_admission_plan_test PRIVATE structural_admission_plan study_assembly)
target_compile_options(structural_admission_plan_test PRIVATE -Wall -Wextra -Werror)
add_test(NAME structural_admission_plan_test COMMAND structural_admission_plan_test)

add_library(prepared_study_owner STATIC src/assembly/prepared_study_owner.cpp src/assembly/prepared_lod_workspace.cpp
    src/assembly/prepared_occurrence_workspace.cpp src/assembly/prepared_composed_exchange.cpp)
target_link_libraries(prepared_study_owner PUBLIC structural_admission_plan)
target_compile_options(prepared_study_owner PRIVATE -Wall -Wextra -Werror)
target_link_libraries(active_workbench PUBLIC prepared_study_owner)
add_executable(prepared_study_owner_test tests/prepared_study_owner_test.cpp)
target_link_libraries(prepared_study_owner_test PRIVATE prepared_study_owner)
target_compile_options(prepared_study_owner_test PRIVATE -Wall -Wextra -Werror)
add_executable(prepared_occurrence_edit_core_test tests/prepared_occurrence_edit_core_test.cpp)
target_link_libraries(prepared_occurrence_edit_core_test PRIVATE prepared_study_owner)
target_compile_options(prepared_occurrence_edit_core_test PRIVATE -Wall -Wextra -Werror)
foreach(workers 1 2)
  foreach(path bulk direct)
    add_test(NAME prepared_occurrence_edit_core_${workers}_${path}
      COMMAND prepared_occurrence_edit_core_test ${workers} ${path})
    set_tests_properties(prepared_occurrence_edit_core_${workers}_${path} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
    add_test(NAME prepared_study_owner_${workers}_${path} COMMAND prepared_study_owner_test ${workers} ${path})
    set_tests_properties(prepared_study_owner_${workers}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
  endforeach()
endforeach()

add_executable(prepared_plan_lifetime_test tests/prepared_plan_lifetime_test.cpp)
target_link_libraries(prepared_plan_lifetime_test PRIVATE prepared_study_owner)
target_compile_options(prepared_plan_lifetime_test PRIVATE -Wall -Wextra -Werror)
foreach(workers 1 2)
  foreach(path bulk direct)
    add_test(NAME prepared_plan_lifetime_${workers}_${path}
      COMMAND prepared_plan_lifetime_test ${workers} ${path})
    set_tests_properties(prepared_plan_lifetime_${workers}_${path} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
  endforeach()
endforeach()

add_executable(active_workbench_test tests/active_workbench_test.cpp)
target_link_libraries(active_workbench_test PRIVATE active_workbench)
add_test(NAME active_workbench_test COMMAND active_workbench_test)
add_executable(active_assembly_test tests/active_assembly_test.cpp)
target_link_libraries(active_assembly_test PRIVATE active_assembly)
target_compile_options(active_assembly_test PRIVATE -Wall -Wextra -Werror)
add_test(NAME active_assembly_test COMMAND active_assembly_test)
add_executable(origin_provenance_test tests/origin_provenance_test.cpp)
target_link_libraries(origin_provenance_test PRIVATE prepared_study_owner)
target_compile_options(origin_provenance_test PRIVATE -Wall -Wextra -Werror)
add_test(NAME origin_provenance_test COMMAND origin_provenance_test)
set_tests_properties(active_workbench_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)

add_executable(active_transfer_experiment tests/active_transfer_experiment.cpp)
target_link_libraries(active_transfer_experiment PRIVATE active_workbench)
add_test(NAME active_transfer_experiment COMMAND active_transfer_experiment)
set_tests_properties(active_transfer_experiment PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 240)

option(HCP_WITH_WARM_INTEGRATION "Build PostgreSQL warm-to-active integration client" OFF)
if(HCP_WITH_WARM_INTEGRATION)
  include(../kernels/database/warm/toolbox.cmake)
  add_executable(warm_active_integration tests/warm_active_integration.cpp)
  target_link_libraries(warm_active_integration PRIVATE active_workbench warm_toolbox)
  add_executable(composed_retained_catalogue_probe tests/composed_retained_catalogue_probe.cpp)
  target_link_libraries(composed_retained_catalogue_probe PRIVATE warm_toolbox)
  target_compile_options(composed_retained_catalogue_probe PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(engine_devices apps/engine_devices.cpp)
target_link_libraries(engine_devices PRIVATE engine_support)

enable_testing()
add_executable(intent_native_test tests/intent_native_test.cpp)
target_link_libraries(intent_native_test PRIVATE engine_support)
target_compile_options(intent_native_test PRIVATE -Wall -Wextra -Werror)
foreach(threads 1 2)
  add_test(NAME intent_native_${threads} COMMAND intent_native_test ${threads})
  set_tests_properties(intent_native_${threads} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
endforeach()
add_executable(precision_test tests/precision_test.cpp)
add_executable(placement_math_test tests/placement_math_test.cpp)
target_link_libraries(placement_math_test PRIVATE engine_support)
foreach(threads 1 2)
  add_test(NAME placement_math_${threads} COMMAND placement_math_test --threads ${threads})
  set_tests_properties(placement_math_${threads} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
endforeach()
target_link_libraries(precision_test PRIVATE engine_support)
foreach(mode bulk direct)
  if(mode STREQUAL "direct")
    set(precision_args --direct)
  else()
    set(precision_args)
  endif()
  add_test(NAME precision_${mode} COMMAND precision_test ${precision_args})
  set_tests_properties(precision_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
endforeach()
add_executable(prepared_launch_test tests/prepared_launch_test.cpp)
target_link_libraries(prepared_launch_test PRIVATE engine_support)
add_test(NAME prepared_launch_test COMMAND prepared_launch_test)
set_tests_properties(prepared_launch_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
add_executable(prepared_execution_test tests/prepared_execution_test.cpp)
target_include_directories(prepared_execution_test PRIVATE tests)
target_link_libraries(prepared_execution_test PRIVATE study_assembly membership_fields)
foreach(mode padded direct large large-direct letters letters-direct)
  set(mode_args)
  if(mode MATCHES "large")
    list(APPEND mode_args --large)
  endif()
  if(mode MATCHES "letters")
    list(APPEND mode_args --letters)
  endif()
  if(mode MATCHES "direct")
    list(APPEND mode_args --direct)
  endif()
  add_test(NAME prepared_execution_${mode} COMMAND prepared_execution_test ${mode_args})
  set_tests_properties(prepared_execution_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
endforeach()

add_executable(prepared_presence_guard_test tests/prepared_presence_guard_test.cpp)
target_link_libraries(prepared_presence_guard_test PRIVATE field_core)
foreach(path bulk direct)
  foreach(site field reset mass-zero mass-stale)
    add_test(NAME prepared_presence_${site}_${path}
        COMMAND prepared_presence_guard_test ${site} ${path})
    set_tests_properties(prepared_presence_${site}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
  endforeach()
endforeach()

add_executable(prepared_update_test tests/prepared_update_test.cpp)
target_include_directories(prepared_update_test PRIVATE tests)
target_link_libraries(prepared_update_test PRIVATE study_assembly membership_fields)
foreach(mode padded direct large large-direct letters letters-direct)
  set(mode_args)
  if(mode MATCHES "large")
    list(APPEND mode_args --large)
  endif()
  if(mode MATCHES "letters")
    list(APPEND mode_args --letters)
  endif()
  if(mode MATCHES "direct")
    list(APPEND mode_args --direct)
  endif()
  add_test(NAME prepared_update_${mode} COMMAND prepared_update_test ${mode_args})
  set_tests_properties(prepared_update_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
endforeach()

add_executable(prepared_geometry_test tests/prepared_geometry_test.cpp)
target_link_libraries(prepared_geometry_test PRIVATE field_core)
foreach(mode padded direct large large-direct maximum maximum-direct large-maximum large-maximum-direct)
  set(mode_args)
  if(mode MATCHES "large")
    list(APPEND mode_args --large)
  endif()
  if(mode MATCHES "maximum")
    list(APPEND mode_args --maximum)
  endif()
  if(mode MATCHES "direct")
    list(APPEND mode_args --direct)
  endif()
  add_test(NAME prepared_geometry_${mode} COMMAND prepared_geometry_test ${mode_args})
  set_tests_properties(prepared_geometry_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
endforeach()

add_executable(cascade_test tests/cascade_test.cpp)
target_link_libraries(cascade_test PRIVATE study_assembly)
foreach(mode padded direct large large-direct maximum maximum-direct large-maximum large-maximum-direct)
  set(cascade_args)
  if(mode MATCHES "direct")
    list(APPEND cascade_args --direct)
  endif()
  if(mode MATCHES "large")
    list(APPEND cascade_args --large)
  endif()
  if(mode MATCHES "maximum")
    list(APPEND cascade_args --maximum)
  endif()
  add_test(NAME cascade_${mode} COMMAND cascade_test ${cascade_args})
  set_tests_properties(cascade_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
endforeach()
add_executable(weighted_cascade_test tests/weighted_cascade_test.cpp)
add_executable(numerical_profile_test tests/numerical_profile_test.cpp)
target_link_libraries(numerical_profile_test PRIVATE study_assembly)
add_executable(cumulative_publication_test tests/cumulative_publication_test.cpp)
target_link_libraries(cumulative_publication_test PRIVATE field_core)
add_executable(weighted_handoff_test tests/weighted_handoff_test.cpp)
target_link_libraries(weighted_handoff_test PRIVATE field_core)
add_executable(live_hierarchy_test tests/live_hierarchy_test.cpp)
target_link_libraries(live_hierarchy_test PRIVATE study_assembly membership_fields exchange_coordination)
add_executable(retained_centroid_targets_test tests/retained_centroid_targets_test.cpp)
target_link_libraries(retained_centroid_targets_test PRIVATE field_core)
add_test(NAME retained_centroid_targets_cpu COMMAND retained_centroid_targets_test)
set_tests_properties(retained_centroid_targets_cpu PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
# Observe transfers/initialization and inject installation failures in this test
# executable only. These mangled names use the Linux Itanium ABI.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_definitions(live_hierarchy_test PRIVATE HCP_TRANSFER_AUDIT)
  target_link_options(live_hierarchy_test PRIVATE
      "-Wl,--wrap=_ZN6engine6uploadERN6taichi4lang7NdarrayEPKvm"
      "-Wl,--wrap=_ZN6engine8readbackERN6taichi4lang7NdarrayEPvm"
      "-Wl,--wrap=_ZN6taichi4lang7Program21fill_ndarray_fast_u32EPNS0_7NdarrayEj"
      "-Wl,--wrap=_ZN5field6detail15CentroidCascade14copy_publishedERKNS_13CascadeResultERN6taichi4lang7NdarrayE"
      "-Wl,--wrap=_ZN5field6detail13LiveHierarchy14commit_refreshERNS_12UpdateResultE"
      "-Wl,--wrap=_ZN6engine7Runtime11synchronizeEv")
endif()
foreach(threads 1 2)
  foreach(path bulk direct)
    set(live_hierarchy_args --threads ${threads})
    if(path STREQUAL "direct")
      list(APPEND live_hierarchy_args --direct)
    endif()
    add_test(NAME live_hierarchy_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args})
    add_test(NAME leaf_failure_diagnostics_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case leaf_failure_diagnostics)
    set_tests_properties(leaf_failure_diagnostics_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
      add_test(NAME hierarchy_seed_transport_${threads}_${path}
          COMMAND live_hierarchy_test ${live_hierarchy_args} --case hierarchy_seed_transport)
      set_tests_properties(hierarchy_seed_transport_${threads}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
      add_test(NAME refresh_transport_${threads}_${path}
          COMMAND live_hierarchy_test ${live_hierarchy_args} --case refresh_transport)
      set_tests_properties(refresh_transport_${threads}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
    endif()
    add_test(NAME live_intent_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case intent_observation)
    set_tests_properties(live_intent_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
    add_test(NAME live_intent_lifecycle_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case intent_lifecycle)
    set_tests_properties(live_intent_lifecycle_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
    add_test(NAME live_intent_trajectories_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case intent_trajectories)
    set_tests_properties(live_intent_trajectories_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
    add_test(NAME live_intent_controls_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case intent_controls)
    set_tests_properties(live_intent_controls_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
    add_test(NAME live_intent_activity_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case intent_activity)
    set_tests_properties(live_intent_activity_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
    add_test(NAME live_intent_geometry_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case intent_geometry)
    set_tests_properties(live_intent_geometry_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
    add_test(NAME live_intent_geometry_motion_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case intent_geometry_motion)
    set_tests_properties(live_intent_geometry_motion_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
    add_test(NAME live_response_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case response_observation)
    set_tests_properties(live_response_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
    foreach(response_case validity lifecycle range reuse)
      add_test(NAME live_response_${response_case}_${threads}_${path}
          COMMAND live_hierarchy_test ${live_hierarchy_args} --case response_${response_case})
      set_tests_properties(live_response_${response_case}_${threads}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
    endforeach()
    # Lifecycle prepares refresh and two placement owners; allow hosted setup time.
    set_tests_properties(live_response_lifecycle_${threads}_${path} PROPERTIES TIMEOUT 600)
    add_test(NAME live_refresh_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case refresh)
    add_test(NAME native_selection_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case selection)
    add_test(NAME contact_tick_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case contact_tick)
    add_test(NAME placement_${threads}_${path}
        COMMAND live_hierarchy_test ${live_hierarchy_args} --case placement)
    # The combined placement/admission/exchange/owner matrix includes bootstrap
    # postclaim failure along with successful shared metadata publication.
    # Hosted placement_2_bulk passed both owner witnesses before the old 20-minute
    # limit killed the final matrix case. Keep every mode/case intact
    # with a bounded 40-minute per-test budget; the hosted job limit stays separate.
    set_tests_properties(placement_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 2400)
    set_tests_properties(contact_tick_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 1200)
    set_tests_properties(native_selection_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
    set_tests_properties(live_refresh_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
    set_tests_properties(live_hierarchy_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
  endforeach()
endforeach()
foreach(threads 1 2)
  foreach(path bulk direct)
    set(weighted_handoff_args --threads ${threads})
    if(path STREQUAL "direct")
      list(APPEND weighted_handoff_args --direct)
    endif()
    add_test(NAME weighted_handoff_${threads}_${path}
        COMMAND weighted_handoff_test ${weighted_handoff_args})
    set_tests_properties(weighted_handoff_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
  endforeach()
endforeach()
foreach(threads 1 2)
  foreach(path bulk direct)
    set(cumulative_args --threads ${threads})
    if(path STREQUAL "direct")
      list(APPEND cumulative_args --direct)
    endif()
    add_test(NAME cumulative_publication_${threads}_${path}
        COMMAND cumulative_publication_test ${cumulative_args})
    set_tests_properties(cumulative_publication_${threads}_${path} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
  endforeach()
endforeach()
target_link_libraries(weighted_cascade_test PRIVATE study_assembly)
foreach(mode padded direct large large-direct maximum maximum-direct large-maximum large-maximum-direct)
  set(weighted_cascade_args)
  if(mode MATCHES "direct")
    list(APPEND weighted_cascade_args --direct)
  endif()
  if(mode MATCHES "large")
    list(APPEND weighted_cascade_args --large)
  endif()
  if(mode MATCHES "maximum")
    list(APPEND weighted_cascade_args --maximum)
  endif()
  add_test(NAME weighted_cascade_${mode} COMMAND weighted_cascade_test ${weighted_cascade_args})
  set_tests_properties(weighted_cascade_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
  add_test(NAME numerical_profile_${mode} COMMAND numerical_profile_test ${weighted_cascade_args})
  set_tests_properties(numerical_profile_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
endforeach()
add_executable(prepared_capacity_test tests/prepared_capacity_test.cpp)
target_link_libraries(prepared_capacity_test PRIVATE field_core)
add_test(NAME prepared_capacity_test COMMAND prepared_capacity_test)

add_executable(source_counts_test tests/source_counts_test.cpp)
target_link_libraries(source_counts_test PRIVATE study_assembly)
foreach(mode padded direct large large-direct)
  set(source_count_args)
  if(mode MATCHES "large")
    list(APPEND source_count_args --large)
  endif()
  if(mode MATCHES "direct")
    list(APPEND source_count_args --direct)
  endif()
  add_test(NAME source_counts_${mode} COMMAND source_counts_test ${source_count_args})
  set_tests_properties(source_counts_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
endforeach()

add_executable(record_map_test tests/record_map_test.cpp)
target_link_libraries(record_map_test PRIVATE engine_support)
add_test(NAME record_map_padded COMMAND record_map_test --records 70 --span 1048576 --cycles 32)
add_test(NAME record_map_direct COMMAND record_map_test --records 70 --span 1048576 --cycles 32 --direct)
add_test(NAME record_map_working_set COMMAND record_map_test --records 4096 --span 16777216 --cycles 32)
add_test(NAME record_map_windowed_batch COMMAND record_map_test --windowed-batch)
set_tests_properties(record_map_windowed_batch PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
set_tests_properties(record_map_padded record_map_direct record_map_working_set PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)

add_executable(native_pool_test tests/native_pool_test.cpp)
target_link_libraries(native_pool_test PRIVATE engine_support)
add_test(NAME native_pool_test COMMAND native_pool_test)
set_tests_properties(native_pool_test PROPERTIES TIMEOUT 30)

add_executable(prepared_space_probe tests/prepared_space_probe.cpp)
target_link_libraries(prepared_space_probe PRIVATE engine_support)
foreach(layout dense-budgeted flat-bitmasked pointer-cold pointer-retained pointer-recycled)
  add_test(NAME prepared_space_${layout}
      COMMAND prepared_space_probe --layout ${layout} --span 70 --repeats 3)
  set_tests_properties(prepared_space_${layout} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
endforeach()

add_executable(engine_smoke_test tests/engine_smoke_test.cpp)
target_include_directories(engine_smoke_test PRIVATE tests)
target_link_libraries(engine_smoke_test PRIVATE engine_support)
add_test(NAME engine_smoke_test COMMAND engine_smoke_test)

add_executable(pointer_lookup_probe tests/pointer_lookup_probe.cpp)
target_link_libraries(pointer_lookup_probe PRIVATE engine_support)
target_compile_options(pointer_lookup_probe PRIVATE -Wall -Wextra -Werror)
foreach(mode local program no-cfg)
  add_test(NAME pointer_lookup_${mode} COMMAND pointer_lookup_probe ${mode})
  set_tests_properties(pointer_lookup_${mode} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 60)
endforeach()

add_executable(primary_allocator_test tests/primary_allocator_test.cpp)
target_link_libraries(primary_allocator_test PRIVATE field_core)
target_compile_options(primary_allocator_test PRIVATE -Wall -Wextra -Werror)
foreach(layout separate dense sparse)
  add_test(NAME primary_allocator_${layout} COMMAND primary_allocator_test ${layout} 2)
  set_tests_properties(primary_allocator_${layout} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 90)
endforeach()

add_test(NAME primary_allocator_shuffled COMMAND primary_allocator_test dense 2 shuffled)
set_tests_properties(primary_allocator_shuffled PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 90)

add_executable(composed_primary_test tests/composed_primary_test.cpp)
target_link_libraries(composed_primary_test PRIVATE composed_snode)
target_compile_options(composed_primary_test PRIVATE -Wall -Wextra -Werror)
add_test(NAME composed_primary_test COMMAND composed_primary_test)
set_tests_properties(composed_primary_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)

add_executable(native_instance_inspection_test tests/native_instance_inspection_test.cpp)
target_link_libraries(native_instance_inspection_test PRIVATE engine_support)
target_compile_options(native_instance_inspection_test PRIVATE -Wall -Wextra)
foreach(workers 1 2)
  add_test(NAME native_instance_inspection_${workers}
      COMMAND native_instance_inspection_test --threads ${workers})
  set_tests_properties(native_instance_inspection_${workers} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
endforeach()
add_executable(allocation_record_test tests/allocation_record_test.cpp)
target_link_libraries(allocation_record_test PRIVATE engine_support)
target_compile_options(allocation_record_test PRIVATE -Wall -Wextra)
add_test(NAME allocation_record_test COMMAND allocation_record_test)
add_executable(owner_backing_test tests/owner_backing_test.cpp)
target_link_libraries(owner_backing_test PRIVATE engine_support)
target_compile_options(owner_backing_test PRIVATE -Wall -Wextra)
add_test(NAME owner_backing_test COMMAND owner_backing_test)
add_executable(prepared_backing_test tests/prepared_backing_test.cpp)
target_link_libraries(prepared_backing_test PRIVATE engine_support)
target_compile_options(prepared_backing_test PRIVATE -Wall -Wextra)
add_test(NAME prepared_backing_test COMMAND prepared_backing_test)
add_executable(reservation_request_test tests/reservation_request_test.cpp)
target_link_libraries(reservation_request_test PRIVATE engine_support)
target_compile_options(reservation_request_test PRIVATE -Wall -Wextra)
add_test(NAME reservation_request_test COMMAND reservation_request_test)
set_tests_properties(engine_smoke_test owner_backing_test prepared_backing_test reservation_request_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)

add_executable(field_test tests/field_test.cpp)
target_include_directories(field_test PRIVATE tests)
target_link_libraries(field_test PRIVATE field_core)
add_test(NAME field_test COMMAND field_test)
set_tests_properties(field_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)

add_executable(activity_test tests/activity_test.cpp)
add_executable(native_activity_test tests/native_activity_test.cpp)
target_include_directories(native_activity_test PRIVATE tests)
target_link_libraries(native_activity_test PRIVATE field_core)
add_test(NAME native_activity_test COMMAND native_activity_test)
set_tests_properties(native_activity_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
add_executable(native_handoff_test tests/native_handoff_test.cpp)
target_link_libraries(native_handoff_test PRIVATE field_core)
foreach(workers 1 2)
  add_test(NAME native_handoff_${workers} COMMAND native_handoff_test --threads ${workers})
  set_tests_properties(native_handoff_${workers} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)
endforeach()
target_include_directories(activity_test PRIVATE tests)
target_link_libraries(activity_test PRIVATE field_core)
add_test(NAME activity_test COMMAND activity_test)
add_test(NAME activity_parallel_test COMMAND activity_test --parallel)
add_test(NAME activity_direct_test COMMAND activity_test --direct --parallel)
set_tests_properties(activity_test activity_parallel_test activity_direct_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)

add_executable(activity_assembly_test tests/activity_assembly_test.cpp)
target_include_directories(activity_assembly_test PRIVATE tests)
target_link_libraries(activity_assembly_test PRIVATE membership_fields study_assembly)
add_test(NAME activity_assembly_test COMMAND activity_assembly_test)
add_test(NAME activity_assembly_direct_test COMMAND activity_assembly_test --direct)
set_tests_properties(activity_assembly_test activity_assembly_direct_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 180)

foreach(suite preparation_test assembly_test)
  add_executable(${suite} tests/${suite}.cpp)
  target_include_directories(${suite} PRIVATE tests)
  target_link_libraries(${suite} PRIVATE study_assembly)
  add_test(NAME ${suite} COMMAND ${suite})
  set_tests_properties(${suite} PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
endforeach()

add_executable(letter_projection_test tests/letter_projection_test.cpp)
target_link_libraries(letter_projection_test PRIVATE letter_projection)
add_test(NAME letter_projection_test COMMAND letter_projection_test)
add_executable(structural_recipe_test tests/structural_recipe_test.cpp)
target_link_libraries(structural_recipe_test PRIVATE membership_fields)
add_test(NAME structural_recipe_test COMMAND structural_recipe_test)

add_executable(letter_projection_native_test tests/letter_projection_native_test.cpp)
target_include_directories(letter_projection_native_test PRIVATE tests)
target_link_libraries(letter_projection_native_test PRIVATE letter_projection study_assembly)
add_test(NAME letter_projection_native_test COMMAND letter_projection_native_test)
set_tests_properties(letter_projection_native_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 60)

add_executable(membership_fields_test tests/membership_fields_test.cpp)
target_link_libraries(membership_fields_test PRIVATE membership_fields)
add_test(NAME membership_fields_test COMMAND membership_fields_test)

add_executable(membership_fields_native_test tests/membership_fields_native_test.cpp)
target_link_libraries(membership_fields_native_test PRIVATE membership_fields study_assembly)
add_test(NAME membership_fields_native_test COMMAND membership_fields_native_test)
set_tests_properties(membership_fields_native_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)

# Proves the >2^31 flattened-index cap is lifted: a 2-axis dense ndarray
# with N chosen so a single cell's flattened offset clears 2^31, written and
# read back through exactly one cell (no bulk iteration).
add_executable(index_cap_test tests/index_cap_test.cpp)
target_include_directories(index_cap_test PRIVATE tests)
target_link_libraries(index_cap_test PRIVATE engine_support)
add_test(NAME index_cap_test COMMAND index_cap_test)
set_tests_properties(index_cap_test PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)

# Only for a CUDA-enabled Taichi build (CI's CPU-only build does not have it):
# a requested CUDA instance must report the backend it actually runs on.
if(ENGINE_TAICHI_WITH_CUDA)
  add_executable(runtime_backend_test tests/runtime_backend_test.cpp)
  target_include_directories(runtime_backend_test PRIVATE tests)
  target_link_libraries(runtime_backend_test PRIVATE engine_support)
  foreach(mode no-driver no-device device)
    add_test(NAME runtime_backend_${mode} COMMAND runtime_backend_test --${mode})
    set_tests_properties(runtime_backend_${mode} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
  endforeach()
endif()

option(HCP_WITH_VIEWPORT "Build the optional offline study snapshot exporter" OFF)
if(HCP_WITH_VIEWPORT)
  add_subdirectory(../tools/viewport/native viewport)
  add_executable(prepared_whole_field_test tests/prepared_whole_field_test.cpp)
  target_link_libraries(prepared_whole_field_test PRIVATE viewport_snapshot)
  target_compile_options(prepared_whole_field_test PRIVATE -Wall -Wextra -Werror)
  foreach(workers 1 2)
    foreach(path bulk direct)
      add_test(NAME prepared_whole_field_${workers}_${path} COMMAND prepared_whole_field_test ${workers} ${path})
      set_tests_properties(prepared_whole_field_${workers}_${path} PROPERTIES ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 600)
    endforeach()
  endforeach()
  add_test(NAME prepared_mixed_whole_field_bulk COMMAND prepared_whole_field_test 1 bulk mixed)
  add_test(NAME prepared_mixed_whole_field_direct COMMAND prepared_whole_field_test 2 direct mixed)
  add_test(NAME prepared_mixed_editable_bulk COMMAND prepared_whole_field_test 1 bulk mixed-editable)
  add_test(NAME prepared_mixed_editable_direct COMMAND prepared_whole_field_test 2 direct mixed-editable)
  set_tests_properties(prepared_mixed_whole_field_bulk prepared_mixed_whole_field_direct
    prepared_mixed_editable_bulk prepared_mixed_editable_direct
    PROPERTIES ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
  add_executable(prepared_occurrence_edit_test tests/prepared_occurrence_edit_test.cpp)
  target_link_libraries(prepared_occurrence_edit_test PRIVATE viewport_snapshot)
  target_compile_options(prepared_occurrence_edit_test PRIVATE -Wall -Wextra -Werror)
  foreach(workers 1 2)
    foreach(path bulk direct)
      add_test(NAME prepared_occurrence_edit_${workers}_${path}
          COMMAND prepared_occurrence_edit_test ${workers} ${path})
      set_tests_properties(prepared_occurrence_edit_${workers}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
    endforeach()
  endforeach()
  target_link_libraries(live_hierarchy_test PRIVATE viewport_snapshot)
  target_compile_definitions(live_hierarchy_test PRIVATE HCP_HAS_VIEWPORT=1)
  target_link_libraries(retained_centroid_targets_test PRIVATE viewport_snapshot)
  target_compile_definitions(retained_centroid_targets_test PRIVATE HCP_HAS_VIEWPORT=1)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_executable(retained_c3_handoff_test tests/retained_c3_handoff_test.cpp)
    target_link_libraries(retained_c3_handoff_test PRIVATE viewport_snapshot)
    target_compile_options(retained_c3_handoff_test PRIVATE -Wall -Wextra -Werror)
    # Count the two existing native hierarchy publication entries in this test.
    target_link_options(retained_c3_handoff_test PRIVATE
        "-Wl,--wrap=_ZN5field6detail13LiveHierarchy7installEmRKNS_19WeightedCascadeSpecEm"
        "-Wl,--wrap=_ZN5field6detail13LiveHierarchy14commit_refreshERNS_12UpdateResultE")
    foreach(workers 1 2)
      foreach(path bulk direct)
        add_test(NAME retained_c3_handoff_${workers}_${path}
            COMMAND retained_c3_handoff_test ${workers} ${path}
                "${CMAKE_CURRENT_SOURCE_DIR}/../tools/viewport/examples/letter-study-tick0.json")
        set_tests_properties(retained_c3_handoff_${workers}_${path} PROPERTIES
            ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
      endforeach()
    endforeach()
    add_executable(active_prepared_submission_test tests/active_prepared_submission_test.cpp)
    target_link_libraries(active_prepared_submission_test PRIVATE viewport_snapshot)
    target_compile_options(active_prepared_submission_test PRIVATE -Wall -Wextra -Werror)
    target_link_options(active_prepared_submission_test PRIVATE
        "-Wl,--wrap=_ZN5field6detail13LiveHierarchy7installEmRKNS_19WeightedCascadeSpecEm"
        "-Wl,--wrap=_ZN5field6detail13LiveHierarchy14commit_refreshERNS_12UpdateResultE")
    foreach(workers 1 2)
      foreach(path bulk direct)
        add_test(NAME active_prepared_submission_${workers}_${path}
            COMMAND active_prepared_submission_test ${workers} ${path})
        set_tests_properties(active_prepared_submission_${workers}_${path} PROPERTIES
            ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
      endforeach()
    endforeach()
    add_executable(prepared_submission_inspection tests/prepared_submission_inspection.cpp)
    target_link_libraries(prepared_submission_inspection PRIVATE viewport_snapshot)
    target_compile_options(prepared_submission_inspection PRIVATE -Wall -Wextra -Werror)
    target_link_options(prepared_submission_inspection PRIVATE
        "-Wl,--wrap=_ZN6engine7RuntimeC1ERKNS_16InstanceSettingsE"
        "-Wl,--wrap=_ZN6engine7RuntimeD1Ev"
        "-Wl,--wrap=_ZN6taichi4lang7Program11synchronizeEv"
        "-Wl,--wrap=_ZN6taichi4lang7Program13launch_kernelERKNS0_18CompiledKernelDataERNS0_20LaunchContextBuilderE"
        "-Wl,--wrap=_ZN6taichi4lang7Program14add_snode_treeESt10unique_ptrINS0_5SNodeESt14default_deleteIS3_EEb"
        "-Wl,--wrap=_ZN6taichi4lang7Program18destroy_snode_treeEPNS0_9SNodeTreeE"
        "-Wl,--wrap=_ZN6taichi4lang7Program21compile_kernel_borrowERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE"
        "-Wl,--wrap=_ZN5field6detail13LiveHierarchy7installEmRKNS_19WeightedCascadeSpecEm"
        "-Wl,--wrap=_ZN5field6detail13LiveHierarchy14commit_refreshERNS_12UpdateResultE")
    foreach(workers 1 2)
      foreach(path bulk direct)
        add_test(NAME prepared_submission_inspection_${workers}_${path}
            COMMAND prepared_submission_inspection ${workers} ${path})
        set_tests_properties(prepared_submission_inspection_${workers}_${path} PROPERTIES
            ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
      endforeach()
    endforeach()
    add_executable(legacy_submission_inspection tests/legacy_submission_inspection.cpp)
    target_link_libraries(legacy_submission_inspection PRIVATE viewport_snapshot)
    target_compile_options(legacy_submission_inspection PRIVATE -Wall -Wextra -Werror)
    target_link_options(legacy_submission_inspection PRIVATE
        "-Wl,--wrap=_ZN6engine7RuntimeC1ERKNS_16InstanceSettingsE"
        "-Wl,--wrap=_ZN6engine7RuntimeD1Ev"
        "-Wl,--wrap=_ZN5field7HarnessD1Ev"
        "-Wl,--wrap=_ZN6taichi4lang7Program11synchronizeEv"
        "-Wl,--wrap=_ZN6taichi4lang7Program13launch_kernelERKNS0_18CompiledKernelDataERNS0_20LaunchContextBuilderE"
        "-Wl,--wrap=_ZN6taichi4lang7Program14add_snode_treeESt10unique_ptrINS0_5SNodeESt14default_deleteIS3_EEb"
        "-Wl,--wrap=_ZN6taichi4lang7Program18destroy_snode_treeEPNS0_9SNodeTreeE"
        "-Wl,--wrap=_ZN6taichi4lang7Program21compile_kernel_borrowERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE")
    foreach(workers 1 2)
      foreach(path bulk direct)
        add_test(NAME legacy_submission_inspection_${workers}_${path}
            COMMAND legacy_submission_inspection ${workers} ${path})
        set_tests_properties(legacy_submission_inspection_${workers}_${path} PROPERTIES
            ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
      endforeach()
    endforeach()
    foreach(inspection_target prepared_submission_inspection legacy_submission_inspection)
      target_link_options(${inspection_target} PRIVATE
          "-Wl,--wrap=_ZN6taichi4lang10JITSession6createEPNS0_17TaichiLLVMContextERKNS0_13CompileConfigENS_4ArchE"
          "-Wl,--wrap=_ZdlPv"
          "-Wl,--wrap=_ZdlPvm"
          "-Wl,--wrap=_ZN6taichi4lang7Program8finalizeEv"
          "-Wl,--wrap=_ZN6taichi4lang19LlvmRuntimeExecutor17create_jit_moduleESt10unique_ptrIN4llvm6ModuleESt14default_deleteIS4_EERi")
    endforeach()
    add_executable(retained_membership_decision_test tests/retained_membership_decision_test.cpp)
    target_link_libraries(retained_membership_decision_test PRIVATE viewport_snapshot)
    target_compile_options(retained_membership_decision_test PRIVATE -Wall -Wextra -Werror)
    target_link_options(retained_membership_decision_test PRIVATE
        "-Wl,--wrap=_Znwm"
        "-Wl,--wrap=_ZN6engine7Runtime11synchronizeEv"
        "-Wl,--wrap=_ZN5field6detail13LiveHierarchy7installEmRKNS_19WeightedCascadeSpecEm"
        "-Wl,--wrap=_ZN5field6detail13LiveHierarchy14commit_refreshERNS_12UpdateResultE"
        "-Wl,--wrap=_ZNK5field7Harness23prepare_retained_growthERKNS_16PreparedCapacityE"
        "-Wl,--wrap=_ZN5field7Harness13tick_preparedEmRKNS_12Parameters64Emm")
    foreach(workers 1 2)
      foreach(path bulk direct)
        add_test(NAME retained_membership_decision_${workers}_${path}
            COMMAND retained_membership_decision_test ${workers} ${path})
        add_test(NAME retained_independent_removal_${workers}_${path}
            COMMAND retained_membership_decision_test ${workers} ${path} --independent-removal)
        add_test(NAME retained_binding_growth_${workers}_${path}
            COMMAND retained_membership_decision_test ${workers} ${path} --retained-binding-growth)
        set_tests_properties(retained_membership_decision_${workers}_${path}
            retained_independent_removal_${workers}_${path}
            retained_binding_growth_${workers}_${path} PROPERTIES
            ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 300)
      endforeach()
    endforeach()
  endif()
endif()

# Every run needs TI_LIB_DIR pointing at the engine's LLVM runtime bitcode.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(compiled_borrow_test tests/compiled_borrow_test.cpp)
  target_link_libraries(compiled_borrow_test PRIVATE engine_support)
  target_compile_options(compiled_borrow_test PRIVATE -Wall -Wextra -Werror)
  target_link_options(compiled_borrow_test PRIVATE
      "-Wl,--wrap=_ZN6taichi4lang7Program21compile_kernel_borrowERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE")
  add_test(NAME compiled_borrow_test COMMAND compiled_borrow_test)
  set_tests_properties(compiled_borrow_test PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
  add_executable(compiled_borrow_provenance_test tests/compiled_borrow_provenance_test.cpp)
  target_link_libraries(compiled_borrow_provenance_test PRIVATE engine_support)
  target_compile_options(compiled_borrow_provenance_test PRIVATE -Wall -Wextra -Werror)
  add_test(NAME compiled_borrow_provenance_test COMMAND compiled_borrow_provenance_test)
  set_tests_properties(compiled_borrow_provenance_test PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
  add_executable(unregistered_removal_test tests/unregistered_removal_test.cpp)
  target_link_libraries(unregistered_removal_test PRIVATE engine_support)
  target_compile_options(unregistered_removal_test PRIVATE -Wall -Wextra -Werror)
  target_link_options(unregistered_removal_test PRIVATE
      "-Wl,--wrap=_ZN6taichi4lang19LlvmRuntimeExecutor17create_jit_moduleESt10unique_ptrIN4llvm6ModuleESt14default_deleteIS4_EERi")
  foreach(workers 1 2)
    foreach(path prepared dynamic)
      add_test(NAME unregistered_removal_${workers}_${path}
          COMMAND unregistered_removal_test ${workers} ${path})
      set_tests_properties(unregistered_removal_${workers}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
    endforeach()
  endforeach()
  add_executable(compiler_jit_counts_test tests/compiler_jit_counts_test.cpp)
  target_link_libraries(compiler_jit_counts_test PRIVATE engine_support)
  target_compile_options(compiler_jit_counts_test PRIVATE -Wall -Wextra -Werror)
  add_test(NAME compiler_jit_counts_test COMMAND compiler_jit_counts_test)
  set_tests_properties(compiler_jit_counts_test PROPERTIES
      ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
  add_executable(native_registration_failure_inspection tests/native_registration_failure_inspection.cpp)
  target_link_libraries(native_registration_failure_inspection PRIVATE engine_support)
  target_compile_options(native_registration_failure_inspection PRIVATE -Wall -Wextra -Werror)
  target_link_options(native_registration_failure_inspection PRIVATE
      "-Wl,--wrap=_ZdlPv"
      "-Wl,--wrap=_ZdlPvm"
      "-Wl,--wrap=_ZN6taichi4lang7Program8finalizeEv"
      "-Wl,--wrap=_ZN6taichi4lang19LlvmRuntimeExecutor17create_jit_moduleESt10unique_ptrIN4llvm6ModuleESt14default_deleteIS4_EERi")
  foreach(workers 1 2)
    foreach(path prepared dynamic)
      add_test(NAME native_registration_failure_${workers}_${path}
          COMMAND native_registration_failure_inspection ${workers} ${path})
      set_tests_properties(native_registration_failure_${workers}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
    endforeach()
  endforeach()
  add_executable(registration_attempt_test tests/registration_attempt_test.cpp)
  target_link_libraries(registration_attempt_test PRIVATE engine_support)
  target_compile_options(registration_attempt_test PRIVATE -Wall -Wextra -Werror)
  target_link_options(registration_attempt_test PRIVATE
      "-Wl,--wrap=_ZN6taichi4lang19LlvmRuntimeExecutor17create_jit_moduleESt10unique_ptrIN4llvm6ModuleESt14default_deleteIS4_EERi")
  foreach(workers 1 2)
    foreach(path prepared dynamic)
      add_test(NAME registration_attempt_${workers}_${path}
          COMMAND registration_attempt_test ${workers} ${path})
      set_tests_properties(registration_attempt_${workers}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
    endforeach()
  endforeach()
  add_executable(cpu_jit_creation_inspection tests/cpu_jit_creation_inspection.cpp)
  target_link_libraries(cpu_jit_creation_inspection PRIVATE engine_support)
  target_compile_options(cpu_jit_creation_inspection PRIVATE -Wall -Wextra -Werror)
  target_link_options(cpu_jit_creation_inspection PRIVATE
      "-Wl,--wrap=_ZN6taichi4lang10JITSession6createEPNS0_17TaichiLLVMContextERKNS0_13CompileConfigENS_4ArchE"
      "-Wl,--wrap=_ZN6taichi4lang19LlvmRuntimeExecutor17create_jit_moduleESt10unique_ptrIN4llvm6ModuleESt14default_deleteIS4_EERi"
      "-Wl,--wrap=_ZN4llvm3orc16ExecutionSession14createJITDylibENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE"
      "-Wl,--wrap=_ZN4llvm3orc16ExecutionSession17getJITDylibByNameENS_9StringRefE"
      "-Wl,--wrap=_ZN4llvm3orc16ExecutionSession6lookupENS_8ArrayRefIPNS0_8JITDylibEEENS0_15SymbolStringPtrENS0_11SymbolStateE"
      "-Wl,--wrap=_ZN6taichi10ThreadPool3runEiiPvPFvS1_iiE"
      "-Wl,--wrap=_ZN4llvm3orc16ExecutionSession10endSessionEv")
  foreach(workers 1 2)
    foreach(path prepared dynamic)
      add_test(NAME cpu_jit_creation_${workers}_${path}
          COMMAND cpu_jit_creation_inspection ${workers} ${path})
      set_tests_properties(cpu_jit_creation_${workers}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
    endforeach()
  endforeach()
  add_executable(native_reclamation_inspection tests/native_reclamation_inspection.cpp)
  target_link_libraries(native_reclamation_inspection PRIVATE engine_support)
  target_compile_options(native_reclamation_inspection PRIVATE -Wall -Wextra -Werror)
  target_link_options(native_reclamation_inspection PRIVATE
      "-Wl,--wrap=_ZN6taichi4lang10JITSession6createEPNS0_17TaichiLLVMContextERKNS0_13CompileConfigENS_4ArchE"
      "-Wl,--wrap=_ZdlPv"
      "-Wl,--wrap=_ZdlPvm"
      "-Wl,--wrap=_ZN6taichi4lang7Program8finalizeEv"
      "-Wl,--wrap=_ZN6taichi4lang19LlvmRuntimeExecutor17create_jit_moduleESt10unique_ptrIN4llvm6ModuleESt14default_deleteIS4_EERi")
  foreach(workers 1 2)
    foreach(path prepared dynamic)
      add_test(NAME native_reclamation_inspection_${workers}_${path}
          COMMAND native_reclamation_inspection ${workers} ${path})
      set_tests_properties(native_reclamation_inspection_${workers}_${path} PROPERTIES
          ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)
    endforeach()
  endforeach()
endif()

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/scripts/engine-env.sh.in"
               "${CMAKE_CURRENT_BINARY_DIR}/engine-env.sh" @ONLY)

# Per-kernel strict math must survive a shared backend JIT in default fast mode.
add_executable(strict_math_test tests/strict_math_test.cpp)
target_link_libraries(strict_math_test PRIVATE engine_support)
add_test(NAME strict_math_cpu COMMAND strict_math_test)
set_tests_properties(strict_math_cpu PROPERTIES
    ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 120)

option(HCP_WITH_CUDA_QUALIFICATION "Enable local GPU qualification tests" OFF)
if(HCP_WITH_CUDA_QUALIFICATION)
  if(NOT ENGINE_TAICHI_WITH_CUDA)
    message(FATAL_ERROR "CUDA qualification requires a CUDA-enabled substrate")
  endif()
  # Explicit local test admission; normal builds preserve the C3 CUDA guard.
  target_compile_definitions(field_core PRIVATE HCP_WITH_CUDA_QUALIFICATION=1)
  add_test(NAME native_handoff_cuda COMMAND native_handoff_test --backend cuda)
  add_test(NAME weighted_handoff_cuda COMMAND weighted_handoff_test --backend cuda)
  add_test(NAME strict_math_cuda COMMAND strict_math_test --cuda)
  add_test(NAME accepted_motion_cuda
      COMMAND cumulative_publication_test --backend cuda --motion-only)
  add_test(NAME retained_centroid_targets_cuda COMMAND retained_centroid_targets_test --cuda)
  set_tests_properties(native_handoff_cuda weighted_handoff_cuda strict_math_cuda
      accepted_motion_cuda retained_centroid_targets_cuda
      PROPERTIES ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}"
      LABELS "cuda-qualification" RUN_SERIAL TRUE TIMEOUT 900)
endif()

# Reads actual emitted PTX; has no CUDA runtime or device dependency.
add_executable(cuda_ptx_audit_test tests/cuda_ptx_audit_test.cpp)
