set(UtilsSources
  CompilationTests.cpp
  BitVectorSetTest.cpp
  DFAMinimizerTest.cpp
  EquivalenceClassMapTest.cpp
  IOTest.cpp
  LLVMIRToSrcTest.cpp
  LLVMShorthandsTest.cpp
  PAMMTest.cpp
  StableVectorTest.cpp
  ValueIdMapTest.cpp
  AnalysisPrinterTest.cpp
  OnTheFlyAnalysisPrinterTest.cpp
  SourceMgrPrinterTest.cpp
  SCCGenericTest.cpp
  IntervalReachabilityTest.cpp
)

if(PHASAR_ENABLE_DYNAMIC_LOG)
  list(APPEND UtilsSources LoggerTest.cpp)
endif()

foreach(TEST_SRC ${UtilsSources})
  add_phasar_unittest(${TEST_SRC})
endforeach(TEST_SRC)

target_compile_options(CompilationTests PRIVATE -Wno-delete-incomplete)
