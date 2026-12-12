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

#include "llvm/Config/llvm-config.h"
#include "llvm/IR/Instruction.h"
#include "llvm/IR/Instructions.h"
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
  /// at the given source location.
  std::pair<std::optional<z3::expr>, std::optional<z3::expr>>
  edgeConstraints(uint32_t Line, uint32_t Col, llvm::StringRef Fun) {
#if LLVM_VERSION_MAJOR >= 23
    constexpr auto BrOpcode = llvm::Instruction::CondBr;
#else
    constexpr auto BrOpcode = llvm::Instruction::Br;
#endif
    const auto *Branch =
        llvm::dyn_cast_or_null<llvm::Instruction>(testingLocInIR(
            LineColFunOp{
                .Line = Line,
                .Col = Col,
                .InFunction = Fun,
                .OpCode = BrOpcode,
            },
            IRDB));
    EXPECT_NE(Branch, nullptr);
    if (!Branch) {
      return {};
    }
    EXPECT_EQ(Branch->getNumSuccessors(), 2U);
    if (Branch->getNumSuccessors() != 2) {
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
    auto [True, False] = edgeConstraints(Line, Col, "_Z10floatGuardf");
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
