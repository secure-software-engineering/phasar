add_phasar_unittest(ExplodedSuperGraphTest.cpp)

if(PHASAR_USE_Z3)
    add_phasar_unittest(PathTracingTest.cpp)
    add_phasar_unittest(PathAwareIterIDESolverTest.cpp)

    target_link_libraries(PathTracingTest
        LINK_PUBLIC
        phasar_llvm_pathsensitivity
        ${Z3_LIBRARIES}
    )
endif()
