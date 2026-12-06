#pragma once

/******************************************************************************
 * Copyright (c) 2026 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#include "phasar/ControlFlow/CFG.h"
#include "phasar/Utils/Macros.h"
#include "phasar/Utils/Printer.h"
#include "phasar/Utils/TypeTraits.h"
#include "phasar/Utils/Utilities.h"

#include "llvm/ADT/SmallVector.h"

#include <concepts>
#include <cstddef>
#include <unordered_map>

namespace llvm {
class Instruction;
class Value;
} // namespace llvm

namespace psr {

template <typename SRTy>
concept IfdsIdeSolverResults =
    requires(const SRTy &SR, SRTy::n_t Inst, SRTy::d_t Fact, SRTy::l_t Val) {
      typename SRTy::n_t;
      typename SRTy::d_t;
      typename SRTy::l_t;

      { SR.resultAt(Inst, Fact) } -> std::convertible_to<typename SRTy::l_t>;

      {
        SR.resultsAt(Inst)
      } -> std::convertible_to<
          std::unordered_map<typename SRTy::d_t, typename SRTy::l_t>>;

      { SR.containsNode(Inst) } -> std::convertible_to<bool>;

      SR.foreachResultEntry(
          psr::DummyFn<std::tuple<typename SRTy::n_t, typename SRTy::d_t,
                                  typename SRTy::l_t>>{});

      /// Number of nodes (==insts) in the results
      { SR.size() } -> std::convertible_to<size_t>;
    };

// For sorting the results in dumpResults()
std::string getMetaDataID(const llvm::Value *V);

template <IfdsIdeSolverResults SRTy, CFG CFGTy>
  requires(CFGDump<CFGTy> &&
           std::same_as<typename SRTy::n_t, typename CFGTy::n_t>)
void dumpIfdsIdeSolverResults(const SRTy &SR, const CFGTy &CF,
                              llvm::raw_ostream &OS,
                              llvm::StringRef SolverName = "IDESolver") {
  using n_t = SRTy::n_t;
  using d_t = SRTy::d_t;
  using l_t = SRTy::l_t;
  using f_t = CFGTy::f_t;

  llvm::SmallVector<std::tuple<n_t, d_t, l_t>, 0> Entries;
  Entries.reserve(SR.size());

  SR.foreachResultEntry(
      [&Entries](auto &&Tup) { Entries.emplace_back(PSR_FWD(Tup)); });

  constexpr size_t TotalWidth = 63;
  const size_t BannerSize = SolverName.size() + sizeof("Raw results");
  const size_t NumFillSpaces = (TotalWidth - BannerSize - 2) / 2;

  OS << "\n***************************************************************\n";
  OS << '*';
  OS.indent(NumFillSpaces) << "Raw " << SolverName << " results";
  OS.indent(NumFillSpaces + (TotalWidth - BannerSize) % 2) << "*\n";
  OS << "***************************************************************\n";

  if (Entries.empty()) {
    OS << "No results computed!" << '\n';
    return;
  }

  std::ranges::sort(Entries, [](const auto &Lhs, const auto &Rhs) {
    const auto &LRow = std::get<0>(Lhs);
    const auto &RRow = std::get<0>(Rhs);
    if constexpr (std::is_same_v<n_t, const llvm::Instruction *>) {
      return StringIDLess{}(getMetaDataID(LRow), getMetaDataID(RRow));
    } else {
      // If non-LLVM IR is used
      return LRow < RRow;
    }
  });

  n_t Prev = n_t{};
  f_t PrevFn = f_t{};
  f_t CurrFn = f_t{};

  std::string Line;
  for (const auto &[Row, Col, Val] : Entries) {
    CurrFn = CF.getFunctionOf(Row);
    if (PrevFn != CurrFn) {
      PrevFn = CurrFn;
      OS << "\n\n============ Results for function '" +
                CF.getFunctionName(CurrFn) + "' ============\n";
    }
    if (Prev != Row) {
      Prev = Row;
      auto NString = NToString(Row);
      Line.assign(NString.size(), '-');
      OS << "\n\nN: " << NString << "\n---" << Line << '\n';
    }
    OS << "\tD: " << DToString(Col) << " | V: " << LToString(Val) << '\n';
  }
  OS << '\n';
}
} // namespace psr
