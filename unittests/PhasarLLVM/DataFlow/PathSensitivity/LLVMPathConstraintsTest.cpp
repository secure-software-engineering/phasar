/******************************************************************************
 * Copyright (c) 2026 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#include "phasar/PhasarLLVM/DataFlow/PathSensitivity/LLVMPathConstraints.h"

#include "phasar/PhasarLLVM/DB/LLVMProjectIRDB.h"

#include "llvm/IR/InstrTypes.h"
#include "llvm/IR/Instruction.h"
#include "llvm/Support/Casting.h"

#include "SrcCodeLocationEntry.h"
#include "TestConfig.h"
#include "gtest/gtest.h"

namespace {

using psr::unittest::LineColFunOp;
using psr::unittest::testingLocInIR;

class LLVMPathConstraintsTest : public ::testing::Test {
protected:
  static constexpr auto PathToLlFiles = PHASAR_BUILD_SUBFOLDER("path_tracing/");

  psr::LLVMProjectIRDB IRDB{PathToLlFiles.str() + "z3_guard_01_cpp_dbg.ll"};
  psr::LLVMPathConstraints LPC;

  /// Returns the constraints of both outgoing edges of the conditional branch
  /// on the comparison at the given source location.
  std::pair<std::optional<z3::expr>, std::optional<z3::expr>>
  edgeConstraints(uint32_t Line, uint32_t Col, llvm::StringRef Fun,
                  unsigned CmpOpcode = llvm::Instruction::ICmp) {
    // Look up the comparison, not the branch: clang versions disagree on the
    // column of the branch, but all place the comparison at its operator.
    const auto *Cmp = llvm::dyn_cast_or_null<llvm::CmpInst>(testingLocInIR(
        LineColFunOp{
            .Line = Line,
            .Col = Col,
            .InFunction = Fun,
            .OpCode = CmpOpcode,
        },
        IRDB));
    EXPECT_NE(Cmp, nullptr);
    if (!Cmp) {
      return {};
    }

    const llvm::Instruction *Branch = nullptr;
    for (const auto *User : Cmp->users()) {
      const auto *Inst = llvm::dyn_cast<llvm::Instruction>(User);
      if (Inst && Inst->isTerminator() && Inst->getNumSuccessors() == 2) {
        Branch = Inst;
        break;
      }
    }
    EXPECT_NE(Branch, nullptr);
    if (!Branch) {
      return {};
    }

    return {
        LPC.getConstraintFromEdge(Branch, &Branch->getSuccessor(0)->front()),
        LPC.getConstraintFromEdge(Branch, &Branch->getSuccessor(1)->front()),
    };
  }
};

TEST_F(LLVMPathConstraintsTest, FloatGuardIsDropped) {
  for (auto [Line, Col] : {std::pair{4U, 9U}, std::pair{5U, 11U}}) {
    auto [True, False] =
        edgeConstraints(Line, Col, "_Z10floatGuardf", llvm::Instruction::FCmp);
    EXPECT_FALSE(True.has_value());
    EXPECT_FALSE(False.has_value());
  }
}

TEST_F(LLVMPathConstraintsTest, PointerGuardIsDropped) {
  for (auto [Line, Col] : {std::pair{13U, 9U}, std::pair{14U, 11U}}) {
    auto [True, False] = edgeConstraints(Line, Col, "_Z12pointerGuardPi");
    EXPECT_FALSE(True.has_value());
    EXPECT_FALSE(False.has_value());
  }
}

TEST_F(LLVMPathConstraintsTest, BitwiseGuardIsDropped) {
  for (auto [Line, Col] : {std::pair{22U, 15U}, std::pair{23U, 17U}}) {
    auto [True, False] = edgeConstraints(Line, Col, "_Z12bitwiseGuardi");
    EXPECT_FALSE(True.has_value());
    EXPECT_FALSE(False.has_value());
  }
}

TEST_F(LLVMPathConstraintsTest, IntegerRangeGuardIsStillEncoded) {
  for (auto [Line, Col] : {std::pair{32U, 9U}, std::pair{33U, 11U}}) {
    auto [True, False] = edgeConstraints(Line, Col, "_Z10rangeGuardi");
    ASSERT_TRUE(True.has_value());
    ASSERT_TRUE(False.has_value());
    EXPECT_TRUE(True->is_bool());
    EXPECT_TRUE(False->is_bool());
  }
}

} // namespace

int main(int Argc, char **Argv) {
  ::testing::InitGoogleTest(&Argc, Argv);
  return RUN_ALL_TESTS();
}
