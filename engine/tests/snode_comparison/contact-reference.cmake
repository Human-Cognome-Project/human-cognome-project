# Load via CMAKE_PROJECT_INCLUDE when configuring the separate #584 checkout.
# The prepared library and headers all come from that checkout. No merge.
if(PROJECT_NAME STREQUAL "engine_workspace")
  function(add_contact_comparison)
    set(test_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    add_executable(snode_contact_reference
        "${test_dir}/main.cpp" "${test_dir}/cases.cpp"
        "${test_dir}/direct.cpp" "${test_dir}/reference.cpp")
    target_link_libraries(snode_contact_reference PRIVATE viewport_snapshot)
    target_include_directories(snode_contact_reference PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_compile_definitions(snode_contact_reference PRIVATE HCP_CONTACT_REFERENCE)
    target_compile_options(snode_contact_reference PRIVATE -Wall -Wextra -Werror -ffp-contract=off)
    foreach(workers 1 2)
      add_test(NAME snode_contact_reference_${workers} COMMAND snode_contact_reference ${workers} pairs)
      set_tests_properties(snode_contact_reference_${workers} PROPERTIES
        ENVIRONMENT "TI_LIB_DIR=${ENGINE_TAICHI_RUNTIME_DIR}" TIMEOUT 900)
    endforeach()
  endfunction()
  cmake_language(DEFER CALL add_contact_comparison)
endif()
