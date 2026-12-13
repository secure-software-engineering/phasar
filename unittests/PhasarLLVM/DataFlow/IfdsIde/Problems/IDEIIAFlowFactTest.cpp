/******************************************************************************
 * Copyright (c) 2026 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#include "phasar/PhasarLLVM/DB/LLVMProjectIRDB.h"
#include "phasar/PhasarLLVM/DataFlow/IfdsIde/Problems/IDEInstInteractionAnalysis.h"

#include "llvm/ADT/SmallVector.h"
#include "llvm/IR/Instruction.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Support/Casting.h"

#include "SrcCodeLocationEntry.h"
#include "TestConfig.h"
#include "gtest/gtest.h"

#include <utility>

using namespace psr;
using psr::unittest::LineColFunOp;

namespace {

class IDEIIAFlowFactTest : public ::testing::Test {
protected:
  static constexpr auto PathToLLFiles =
      PHASAR_BUILD_SUBFOLDER("inst_interaction/");

  const llvm::GetElementPtrInst *getGep(const LLVMProjectIRDB &IRDB,
                                        unsigned Col) {
    return llvm::cast<llvm::GetElementPtrInst>(psr::unittest::testingLocInIR(
        LineColFunOp{15, Col, "main", llvm::Instruction::GetElementPtr}, IRDB));
  }
};

TEST_F(IDEIIAFlowFactTest, FieldDescWithinKLimitIsAccepted) {
  LLVMProjectIRDB IRDB(PathToLLFiles + "struct_03_cpp_dbg.ll");
  ASSERT_TRUE(IRDB.isValid());

  const auto *Outer = getGep(IRDB, 5);
  const auto *Inner = getGep(IRDB, 7);
  ASSERT_NE(nullptr, Outer);
  ASSERT_NE(nullptr, Inner);

  llvm::SmallVector<const llvm::GetElementPtrInst *, IDEIIAFlowFact::KLimit>
      FieldDesc = {Inner, Outer};
  ASSERT_EQ(IDEIIAFlowFact::KLimit, FieldDesc.size());

  IDEIIAFlowFact Fact(Outer->getPointerOperand(), std::move(FieldDesc));
  EXPECT_EQ(IDEIIAFlowFact::KLimit, Fact.getField().size());
}

TEST_F(IDEIIAFlowFactTest, FieldDescExceedingKLimitIsRejected) {
  LLVMProjectIRDB IRDB(PathToLLFiles + "struct_03_cpp_dbg.ll");
  ASSERT_TRUE(IRDB.isValid());

  const auto *Outer = getGep(IRDB, 5);
  const auto *Middle = getGep(IRDB, 7);
  const auto *Inner = getGep(IRDB, 9);
  ASSERT_NE(nullptr, Outer);
  ASSERT_NE(nullptr, Middle);
  ASSERT_NE(nullptr, Inner);

  llvm::SmallVector<const llvm::GetElementPtrInst *, IDEIIAFlowFact::KLimit>
      FieldDesc = {Inner, Middle, Outer};
  ASSERT_GT(FieldDesc.size(), IDEIIAFlowFact::KLimit);

  // The check is an assertion, so it is only active in debug builds.
  EXPECT_DEBUG_DEATH(
      {
        IDEIIAFlowFact Fact(Outer->getPointerOperand(), std::move(FieldDesc));
        (void)Fact;
      },
      "Field descriptor exceeds k-limit");
}

} // namespace

int main(int Argc, char **Argv) {
  ::testing::InitGoogleTest(&Argc, Argv);
  return RUN_ALL_TESTS();
}
