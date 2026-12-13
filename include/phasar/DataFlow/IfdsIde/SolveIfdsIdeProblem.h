#pragma once

/******************************************************************************
 * Copyright (c) 2026 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#include "phasar/DataFlow/IfdsIde/IDEProblem.h"
#include "phasar/DataFlow/IfdsIde/Solver/IterativeIDESolver.h"

namespace psr {

template <IDEProblem ProblemTy>
OwningIdBasedSolverResults<typename ProblemTy::ProblemAnalysisDomain::n_t,
                           typename ProblemTy::ProblemAnalysisDomain::d_t,
                           typename ProblemTy::ProblemAnalysisDomain::l_t>
solveIDEProblem(ProblemTy &Problem, const ICFG auto &ICF) {
  IterativeIDESolver Solver(&Problem, &ICF);
  Solver.solve();
  return Solver.consumeSolverResults();
}

template <IFDSProblem ProblemTy>
OwningIdBasedSolverResults<typename ProblemTy::ProblemAnalysisDomain::n_t,
                           typename ProblemTy::ProblemAnalysisDomain::d_t,
                           typename ProblemTy::ProblemAnalysisDomain::l_t>
solveIFDSProblem(ProblemTy &Problem, const ICFG auto &ICF) {
  IterativeIDESolver Solver(&Problem, &ICF);
  Solver.solve();
  return Solver.consumeSolverResults();
}

} // namespace psr
