/******************************************************************************
 * Copyright (c) 2023 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#ifndef PHASAR_CONTROLLER_ANALYSISCONTROLLERINTERNAL_H
#define PHASAR_CONTROLLER_ANALYSISCONTROLLERINTERNAL_H

#include "phasar/ControlFlow/ICFG.h"
#include "phasar/DataFlow/IfdsIde/IFDSProblem.h"
#include "phasar/PhasarLLVM/SimpleAnalysisConstructor.h"
#include "phasar/PhasarLLVM/TaintConfig/LLVMTaintConfig.h"
#include "phasar/Utils/IO.h"
#include "phasar/Utils/Timer.h"

#include "llvm/ADT/StringRef.h"
#include "llvm/Support/Compiler.h"

#include "AnalysisController.h"

namespace psr {
template <typename T, typename U, ICFG I> class IDESolver;
template <IFDSProblem ProblemTy, typename StaticSolverConfigTy, ICFG ICFGTy>
class IterativeIDESolver;
} // namespace psr

namespace psr::controller {

LLVM_LIBRARY_VISIBILITY void executeIFDSUninitVar(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIFDSConst(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIFDSTaint(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIFDSCFLEnvTaint(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeMonoIFDSTaint(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIFDSType(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIFDSSolverTest(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void
executeIFDSFieldSensTaint(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIDEXTaint(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIDEOpenSSLTS(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIDECSTDIOTS(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIDELinearConst(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIDESolverTest(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIDEIIA(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeIDEFIIA(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void
executeIntraMonoFullConstant(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void
executeIntraMonoSolverTest(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeSparseIFDSTaint(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeDFITaint(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void
executeInterMonoSolverTest(AnalysisController &Data);
LLVM_LIBRARY_VISIBILITY void executeInterMonoTaint(AnalysisController &Data);

///
/// \brief The maximum length of the CallStrings used in the InterMonoSolver
///
static constexpr unsigned K = 3;

[[nodiscard]] LLVM_LIBRARY_VISIBILITY LLVMTaintConfig
makeTaintConfig(AnalysisController &Data);

template <typename T>
static void statsEmitter(llvm::raw_ostream &OS, const T & /*Solver*/) {
  OS << "No solver-stats available!\n";
}
template <typename T, typename U, typename I>
static void statsEmitter(llvm::raw_ostream &OS,
                         const IDESolver<T, U, I> &Solver);
template <typename T, typename U, typename I>
  requires U::EnableStatistics
static void statsEmitter(llvm::raw_ostream &OS,
                         const IterativeIDESolver<T, U, I> &Solver);

template <typename T>
static void emitRequestedDataFlowResults(AnalysisController &Data, T &Solver) {
  auto EmitterOptions = Data.EmitterOptions;
  const auto &ResultDirectory = Data.ResultDirectory;

  const auto PrintResult = [&ResultDirectory](llvm::StringRef Suffix,
                                              auto WithStream) {
    if (!ResultDirectory.empty()) {
      if (auto OFS = openFileStream(ResultDirectory + Suffix)) {
        WithStream(*OFS);
      }
    } else {
      WithStream(llvm::outs());
    }
  };

  if (EmitterOptions & AnalysisControllerEmitterOptions::EmitTextReport) {
    PrintResult("/psr-report.txt",
                [&](auto &OS) { Solver.emitTextReport(OS); });
  }
  if (EmitterOptions & AnalysisControllerEmitterOptions::EmitGraphicalReport) {
    PrintResult("/psr-report.html", [&](auto &OS) {
      if constexpr (requires() { Solver.emitGraphicalReport(llvm::outs()); }) {
        Solver.emitGraphicalReport(OS);
      } else {
        OS << "Graphical report not available!\n";
      }
    });
  }
  if (EmitterOptions & AnalysisControllerEmitterOptions::EmitRawResults) {
    PrintResult("/psr-raw-results.txt",
                [&](auto &OS) { Solver.dumpResults(OS); });
  }
  if (EmitterOptions & AnalysisControllerEmitterOptions::EmitESGAsDot) {
    llvm::outs() << "Front-end support for 'EmitESGAsDot' to be implemented\n";
  }
  if (EmitterOptions & AnalysisControllerEmitterOptions::EmitStatisticsAsText) {
    statsEmitter(llvm::outs(), Solver);
  }
}

} // namespace psr::controller

#endif // PHASAR_CONTROLLER_ANALYSISCONTROLLERINTERNAL_H
