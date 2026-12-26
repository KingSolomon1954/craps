if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  option(COVERAGE "Enable code coverage report" OFF)

  if(COVERAGE)
    set(Coverage_JUNIT_OUTPUT "report.xml" CACHE STRING "Filename where test report is stored" )
    include(${PROJECT_TOP}/tools/cmake/CodeCoverage.cmake)

    # lcov 2 stops on oddities it finds in gcov's data for the doctest
    # macros, which lcov 1 let pass.
    set(LCOV_IGNORE --ignore-errors inconsistent,mismatch,unused)
    
    if(NOT COVERAGE_EXCLUDES)
      set(COVERAGE_EXCLUDES "")
    endif()
  
    list(APPEND COVERAGE_EXCLUDES "/usr/include/*" "/usr/local/include/*" "/opt/rh/*" "/root/*"
      "${CMAKE_CURRENT_BINARY_DIR}/*" "${PROJECT_SOURCE_DIR}/main/utest/*" "${PROJECT_SOURCE_DIR}/lib-gen/utest/*"
      "${PROJECT_SOURCE_DIR}/lib-codec/utest/*"
      )

    # The tests are multi-threaded. Without this the threads corrupt each
    # other's counts, and lcov 2 stops on the negative counts that result.
    string(APPEND COVERAGE_COMPILER_FLAGS " -fprofile-update=atomic")
    append_coverage_compiler_flags()
    setup_target_for_coverage_lcov(NAME coverage EXECUTABLE ${CMAKE_CTEST_COMMAND}
      LCOV_ARGS ${LCOV_IGNORE} GENHTML_ARGS ${LCOV_IGNORE})
  endif()
else()
  add_custom_target(coverage
    COMMAND echo "Not available. Only available with Debug build."
    )
endif()
