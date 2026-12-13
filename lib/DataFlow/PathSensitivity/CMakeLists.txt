file(GLOB_RECURSE PATHSENSITIVITY_SRC *.h *.cpp)

if(PHASAR_USE_Z3)
  set(ADDITIONAL_LINK_LIBS z3)
endif()

add_phasar_library(phasar_dataflow_pathsensitivity
  ${PATHSENSITIVITY_SRC}

  LINK_PRIVATE
    nlohmann_json::nlohmann_json
    ${ADDITIONAL_LINK_LIBS}

  LLVM_LINK_COMPONENTS
    Support

  MODULE_FILES
    PathSensitivity.cppm
)
