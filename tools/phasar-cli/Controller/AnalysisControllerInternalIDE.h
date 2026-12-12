/******************************************************************************
 * Copyright (c) 2023 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#ifndef PHASAR_CONTROLLER_ANALYSISCONTROLLERINTERNALIDE_H
#define PHASAR_CONTROLLER_ANALYSISCONTROLLERINTERNALIDE_H

#include "phasar/DataFlow/IfdsIde/Solver/IDESolver.h"
#include "phasar/DataFlow/IfdsIde/Solver/IFDSSolver.h"
#include "phasar/DataFlow/IfdsIde/Solver/IterativeIDESolver.h"
#include "phasar/DataFlow/IfdsIde/Solver/StaticIDESolverConfig.h"
#include "phasar/PhasarLLVM/ControlFlow/SparseLLVMBasedCFG.h"
#include "phasar/PhasarLLVM/ControlFlow/SparseLLVMBasedICFGView.h"

#include "AnalysisControllerInternal.h"

#include <type_traits>

namespace psr::controller {

template <typename T, typename U, typename I>
static void statsEmitter(llvm::raw_ostream &OS,
                         const IDESolver<T, U, I> &Solver) {
  OS << "\nEdgeFunction Statistics:\n";
  Solver.printEdgeFunctionStatistics(OS);
}

template <typename T, typename U, typename I>
  requires U::EnableStatistics
static void statsEmitter(llvm::raw_ostream &OS,
                         const IterativeIDESolver<T, U, I> &Solver) {
  OS << "\nEdgeFunction Statistics:\n";
  Solver.dumpStats(OS);
}

template <typename ProblemTy, ICFG I, bool EnableStats>
static void
executeIfdsIdeAnalysisImpl(AnalysisController &Data, ProblemTy &Problem,
                           const I &ICF,
                           std::bool_constant<EnableStats> /*unused*/) {
  IterativeIDESolver<
      ProblemTy, WithStats<DefaultIDESolverConfig<ProblemTy>, EnableStats>, I>
      Solver(&Problem, &ICF);
  {
    std::optional<Timer> MeasureTime;
    if (Data.EmitterOptions &
        AnalysisControllerEmitterOptions::EmitStatisticsAsText) {
      MeasureTime.emplace([](auto Elapsed) {
        llvm::outs() << "Elapsed: " << hms{Elapsed} << '\n';
      });
    }

    Solver.solve();
  }
  emitRequestedDataFlowResults(Data, Solver);
}

template <typename ProblemTy, typename... ArgTys>
static void executeIfdsIdeAnalysisWithICFG(AnalysisController &Data,
                                           const ICFG auto &ICF,
                                           ArgTys &&...Args) {
  auto Problem =
      createAnalysisProblem<ProblemTy>(Data.HA, std::forward<ArgTys>(Args)...);

  // TODO: Support solver options from IFDSIDESolverConfig here

  if (Data.EmitterOptions &
      AnalysisControllerEmitterOptions::EmitStatisticsAsText) {
    executeIfdsIdeAnalysisImpl(Data, Problem, ICF, std::true_type{});
  } else {
    executeIfdsIdeAnalysisImpl(Data, Problem, ICF, std::false_type{});
  }
}

template <typename ProblemTy, typename... ArgTys>
static void executeIFDSAnalysis(AnalysisController &Data, ArgTys &&...Args) {
  executeIfdsIdeAnalysisWithICFG<ProblemTy>(Data, Data.HA.getICFG(),
                                            PSR_FWD(Args)...);
}

template <typename ProblemTy, typename... ArgTys>
static void executeSparseIFDSAnalysis(AnalysisController &Data,
                                      ArgTys &&...Args) {
  SparseLLVMBasedICFGView SVFG(&Data.HA.getICFG(), Data.HA.getAliasInfo());
  executeIfdsIdeAnalysisWithICFG<ProblemTy>(Data, SVFG, PSR_FWD(Args)...);
}

template <typename ProblemTy, typename... ArgTys>
static void executeIDEAnalysis(AnalysisController &Data, ArgTys &&...Args) {
  executeIfdsIdeAnalysisWithICFG<ProblemTy>(Data, Data.HA.getICFG(),
                                            PSR_FWD(Args)...);
}

template <typename ProblemTy, typename... ArgTys>
static void executeSparseIDEAnalysis(AnalysisController &Data,
                                     ArgTys &&...Args) {
  SparseLLVMBasedICFGView SVFG(&Data.HA.getICFG(), Data.HA.getAliasInfo());
  executeIfdsIdeAnalysisWithICFG<ProblemTy>(Data, SVFG, PSR_FWD(Args)...);
}

} // namespace psr::controller

#endif // PHASAR_CONTROLLER_ANALYSISCONTROLLERINTERNALMONO_H
