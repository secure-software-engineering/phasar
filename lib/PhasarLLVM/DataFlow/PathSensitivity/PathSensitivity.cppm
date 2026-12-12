module;

#include "phasar/Config/phasar-config.h"
#include "phasar/DataFlow/PathSensitivity/ExplodedSuperGraph.h"
#include "phasar/DataFlow/PathSensitivity/PathSensitivityConfig.h"
#include "phasar/DataFlow/PathSensitivity/PathSensitivityManager.h"
#include "phasar/DataFlow/PathSensitivity/PathSensitivityManagerBase.h"
#include "phasar/DataFlow/PathSensitivity/PathSensitivityManagerMixin.h"

#if PHASAR_USE_Z3
#include "phasar/PhasarLLVM/DataFlow/PathSensitivity/LLVMPathConstraints.h"
#include "phasar/PhasarLLVM/DataFlow/PathSensitivity/Z3BasedPathSensitivityConfig.h"
#include "phasar/PhasarLLVM/DataFlow/PathSensitivity/Z3BasedPathSensitvityManager.h"
#endif

export module phasar.llvm.dataflow.pathsensitivity;

export namespace psr {
using psr::ExplodedSuperGraph;
using psr::PathSensitivityConfig;
using psr::PathSensitivityManager;
using psr::PathSensitivityManagerBase;
using psr::PathSensitivityManagerMixin;
#if PHASAR_USE_Z3
using psr::LLVMPathConstraints;
using psr::Z3BasedPathSensitivityConfig;
using psr::Z3BasedPathSensitivityManager;
using psr::Z3BasedPathSensitivityManagerBase;
#endif
} // namespace psr
