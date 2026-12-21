# Load via CMAKE_PROJECT_INCLUDE when configuring the separate #586 checkout.
# The prepared library and headers all come from that checkout. No merge.
if(PROJECT_NAME STREQUAL "engine_workspace")
  function(add_geometry_comparison)
    set(test_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    add_executable(snode_geometry_reference
        "${test_dir}/reuse.cpp"
        "${test_dir}/live.cpp" "${test_dir}/main.cpp" "${test_dir}/cases.cpp"
        "${test_dir}/direct.cpp" "${test_dir}/reference.cpp")
    target_link_libraries(snode_geometry_reference PRIVATE viewport_snapshot)
    target_include_directories(snode_geometry_reference PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_compile_definitions(snode_geometry_reference PRIVATE HCP_GEOMETRY_REFERENCE)
    target_compile_options(snode_geometry_reference PRIVATE -Wall -Wextra -Werror -ffp-contract=off)
    # Explicit Linux measurement target. Keep linker probes out of CTest.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND HCP_WITH_WARM_INTEGRATION)
      add_executable(snode_cost EXCLUDE_FROM_ALL
        "${test_dir}/live.cpp" "${test_dir}/main.cpp" "${test_dir}/cases.cpp"
        "${test_dir}/direct.cpp" "${test_dir}/reference.cpp" "${test_dir}/cost.cpp"
        "${test_dir}/sparse.cpp" "${test_dir}/reuse.cpp")
      target_link_libraries(snode_cost PRIVATE viewport_live_study_commands warm_toolbox)
      target_include_directories(snode_cost PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
      target_compile_definitions(snode_cost PRIVATE HCP_GEOMETRY_REFERENCE HCP_COST)
      target_compile_options(snode_cost PRIVATE -Wall -Wextra -Werror -ffp-contract=off)
      target_link_options(snode_cost PRIVATE
        "-Wl,--wrap=_ZN5field7Harness22refresh_live_hierarchyEmPKNS_13UpdateCommandEmRKNS_15LiveRefreshSpecEm"
        "-Wl,--wrap=_ZN6taichi4lang7Program11synchronizeEv"
        "-Wl,--wrap=_ZN6taichi4lang7Program13launch_kernelERKNS0_18CompiledKernelDataERNS0_20LaunchContextBuilderE"
        "-Wl,--wrap=_ZN6taichi4lang7Program14compile_kernelERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE"
        "-Wl,--wrap=_ZN6taichi4lang7Program21compile_kernel_borrowERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE"
        "-Wl,--wrap=_ZN6taichi4lang7Program14add_snode_treeESt10unique_ptrINS0_5SNodeESt14default_deleteIS3_EEb"
        "-Wl,--wrap=_ZN6taichi4lang7Program18destroy_snode_treeEPNS0_9SNodeTreeE"
        "-Wl,--wrap=_ZN6engine6uploadERN6taichi4lang7NdarrayEPKvm"
        "-Wl,--wrap=_ZN6engine8readbackERN6taichi4lang7NdarrayEPvm"
        "-Wl,--wrap=_Znwm"
        "-Wl,--wrap=_ZdlPv"
        "-Wl,--wrap=_ZdlPvm")
    endif()
    foreach(workers 1 2)
      add_test(NAME snode_reuse_reference_${workers} COMMAND snode_geometry_reference ${workers} reuse)
      set_tests_properties(snode_reuse_reference_${workers} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
      add_test(NAME snode_geometry_reference_${workers} COMMAND snode_geometry_reference ${workers} live)
      set_tests_properties(snode_geometry_reference_${workers} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
    endforeach()
  endfunction()
  cmake_language(DEFER CALL add_geometry_comparison)
endif()
