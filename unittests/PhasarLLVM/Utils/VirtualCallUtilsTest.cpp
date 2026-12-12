/******************************************************************************
 * Copyright (c) 2026 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#include "phasar/PhasarLLVM/Utils/VirtualCallUtils.h"

#include "phasar/PhasarLLVM/DB/LLVMProjectIRDB.h"

#include "llvm/IR/Function.h"
#include "llvm/IR/InstIterator.h"
#include "llvm/IR/Instructions.h"

#include "TestConfig.h"
#include "gtest/gtest.h"

using namespace psr;

TEST(VirtualCallUtils, ConsistentCallRespectsDereferenceableBytes) {
  LLVMProjectIRDB IRDB(unittest::PathToLLTestFiles +
                       "call_graphs/function_pointer_4_cpp_dbg.ll");
  const auto *Main = IRDB.getFunctionDefinition("main");
  const auto *ReadSmall = IRDB.getFunctionDefinition("_Z9readSmallRK5Small");
  const auto *ReadLarge = IRDB.getFunctionDefinition("_Z9readLargeRK5Large");
  ASSERT_NE(Main, nullptr);
  ASSERT_NE(ReadSmall, nullptr);
  ASSERT_NE(ReadLarge, nullptr);

  const llvm::CallBase *Indirect = nullptr;
  for (const auto &Inst : llvm::instructions(Main)) {
    if (const auto *Call = llvm::dyn_cast<llvm::CallBase>(&Inst);
        Call && Call->isIndirectCall()) {
      Indirect = Call;
    }
  }
  ASSERT_NE(Indirect, nullptr);

  EXPECT_TRUE(isConsistentCall(Indirect, ReadSmall));
  // The actual is a 4-byte object, but readLarge requires 64 bytes.
  EXPECT_FALSE(isConsistentCall(Indirect, ReadLarge));
}

int main(int Argc, char **Argv) {
  ::testing::InitGoogleTest(&Argc, Argv);
  return RUN_ALL_TESTS();
}
