# Load via CMAKE_PROJECT_INCLUDE when configuring the separate #586 checkout.
# The prepared library and headers all come from that checkout. No merge.
if(PROJECT_NAME STREQUAL "engine_workspace")
  function(add_geometry_comparison)
    set(test_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    add_executable(snode_geometry_reference
        "${test_dir}/live.cpp" "${test_dir}/main.cpp" "${test_dir}/cases.cpp"
        "${test_dir}/direct.cpp" "${test_dir}/reference.cpp")
    target_link_libraries(snode_geometry_reference PRIVATE viewport_snapshot)
    target_include_directories(snode_geometry_reference PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_compile_definitions(snode_geometry_reference PRIVATE HCP_GEOMETRY_REFERENCE)
    target_compile_options(snode_geometry_reference PRIVATE -Wall -Wextra -Werror -ffp-contract=off)
    foreach(workers 1 2)
      add_test(NAME snode_geometry_reference_${workers} COMMAND snode_geometry_reference ${workers} live)
      set_tests_properties(snode_geometry_reference_${workers} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
    endforeach()
  endfunction()
  cmake_language(DEFER CALL add_geometry_comparison)
endif()
