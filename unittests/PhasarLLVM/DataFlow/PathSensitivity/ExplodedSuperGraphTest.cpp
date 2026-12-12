/******************************************************************************
 * Copyright (c) 2026 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#include "phasar/DataFlow/PathSensitivity/ExplodedSuperGraph.h"

#include "phasar/PhasarLLVM/DB/LLVMProjectIRDB.h"

#include "llvm/IR/Instruction.h"
#include "llvm/Support/Casting.h"

#include "SrcCodeLocationEntry.h"
#include "TestConfig.h"
#include "gtest/gtest.h"

#include <array>

namespace {

struct IntegerFactDomain {
  using n_t = const llvm::Instruction *;
  using d_t = int;
};

using Graph = psr::ExplodedSuperGraph<IntegerFactDomain>;

class ExplodedSuperGraphTest : public ::testing::Test {
protected:
  static constexpr auto PathToLlFiles = PHASAR_BUILD_SUBFOLDER("path_tracing/");

  psr::LLVMProjectIRDB IRDB{PathToLlFiles.str() + "esg_01_cpp_dbg.ll"};

  // The stores to A, B, C and D in main(); all in the same basic block.
  const llvm::Instruction *storeAtLine(uint32_t Line) {
    return llvm::cast<llvm::Instruction>(psr::unittest::testingLocInIR(
        psr::unittest::LineColFunOp{
            .Line = Line,
            .Col = 7,
            .InFunction = "main",
            .OpCode = llvm::Instruction::Store,
        },
        IRDB));
  }
};

TEST_F(ExplodedSuperGraphTest, SeedFanoutKeepsIncomingFactIdentity) {
  const auto *Seed = storeAtLine(5);
  const auto *AfterSeed = storeAtLine(6);

  // Zero-to-taint generation can enumerate the zero and the generated fact in
  // either order. The incoming (Seed, zero) lookup must still name zero.
  for (const auto &Order : {std::array{0, 1}, std::array{1, 0}}) {
    SCOPED_TRACE(Order[0]);
    Graph ESG(/*ZeroValue=*/0);
    ESG.saveEdges(Seed, 0, AfterSeed, Order, psr::ESGEdgeKind::Normal);

    const auto Incoming = ESG.getNodeOrNull(Seed, 0);
    ASSERT_TRUE(Incoming);
    EXPECT_EQ(Incoming.value(), 0);

    const auto Generated = ESG.getNodeOrNull(AfterSeed, 1);
    ASSERT_TRUE(Generated);
    EXPECT_EQ(Generated.value(), 1);

    ESG.saveEdges(Seed, 0, AfterSeed, Order, psr::ESGEdgeKind::Normal);
    EXPECT_EQ(ESG.getNodeOrNull(Seed, 0).value(), 0);
  }
}

TEST_F(ExplodedSuperGraphTest,
       RepeatedIdentitySeedDoesNotBecomeItsOwnPredecessor) {
  const auto *BeforeSeed = storeAtLine(5);
  const auto *Seed = storeAtLine(6);
  const auto *AfterSeed = storeAtLine(7);

  Graph ESG(/*ZeroValue=*/0);
  ESG.saveEdges(BeforeSeed, 0, Seed, std::array{0}, psr::ESGEdgeKind::Normal);
  ESG.saveEdges(Seed, 0, AfterSeed, std::array{1}, psr::ESGEdgeKind::Normal);
  // The generated fact can reach the successor before the same fact's initial
  // seed is processed. Its root is then an alternative of that successor.
  ESG.saveEdges(Seed, 1, AfterSeed, std::array{1}, psr::ESGEdgeKind::Normal);

  const auto Root = ESG.getNodeOrNull(Seed, 1);
  const auto Successor = ESG.getNodeOrNull(AfterSeed, 1);
  ASSERT_TRUE(Root);
  ASSERT_TRUE(Successor);
  ASSERT_FALSE(Root.predecessor());
  ASSERT_EQ(Successor.getNumNeighbors(), 1U);
  ASSERT_EQ(*Successor.neighbors().begin(), Root);
  const auto RecordedSize = ESG.size();

  ESG.saveEdges(Seed, 1, AfterSeed, std::array{1}, psr::ESGEdgeKind::Normal);
  EXPECT_EQ(ESG.size(), RecordedSize);
  EXPECT_EQ(Successor.getNumNeighbors(), 1U);
  EXPECT_FALSE(Root.predecessor());
}

TEST_F(ExplodedSuperGraphTest, PreservesSeedRootWhenALoopAddsABackedge) {
  const auto *Seed = storeAtLine(5);
  const auto *AfterSeed = storeAtLine(6);
  const auto *LoopState = storeAtLine(7);

  Graph ESG(/*ZeroValue=*/0);
  ESG.saveEdges(Seed, 1, AfterSeed, std::array{1}, psr::ESGEdgeKind::Normal);
  ESG.saveEdges(AfterSeed, 1, LoopState, std::array{2},
                psr::ESGEdgeKind::Normal);
  ESG.saveEdges(LoopState, 2, Seed, std::array{1}, psr::ESGEdgeKind::Normal);
  // Adding the same edge again must not change anything.
  ESG.saveEdges(LoopState, 2, Seed, std::array{1}, psr::ESGEdgeKind::Normal);

  const auto SeedRoot = ESG.getNodeOrNull(Seed, 1);
  ASSERT_TRUE(SeedRoot);
  EXPECT_FALSE(SeedRoot.predecessor());
  ASSERT_EQ(SeedRoot.getNumNeighbors(), 1U);

  const auto Backedge = *SeedRoot.neighbors().begin();
  EXPECT_EQ(Backedge.source(), LoopState);
  ASSERT_TRUE(Backedge.predecessor());
  EXPECT_EQ(Backedge.predecessor().source(), AfterSeed);
}

TEST_F(ExplodedSuperGraphTest, NumNeighborsCountsEveryAlternative) {
  const auto *Seed = storeAtLine(5);
  const auto *AfterSeed = storeAtLine(6);
  const auto *LoopState = storeAtLine(7);

  Graph ESG(/*ZeroValue=*/0);
  ESG.saveEdges(Seed, 1, AfterSeed, std::array{1}, psr::ESGEdgeKind::Normal);
  ESG.saveEdges(AfterSeed, 1, LoopState, std::array{2, 3},
                psr::ESGEdgeKind::Normal);
  // Two different predecessors lead back to the same seed root.
  ESG.saveEdges(LoopState, 2, Seed, std::array{1}, psr::ESGEdgeKind::Normal);
  ESG.saveEdges(LoopState, 3, Seed, std::array{1}, psr::ESGEdgeKind::Normal);

  const auto SeedRoot = ESG.getNodeOrNull(Seed, 1);
  ASSERT_TRUE(SeedRoot);
  EXPECT_EQ(SeedRoot.getNumNeighbors(), 2U);
}

} // namespace

int main(int Argc, char **Argv) {
  ::testing::InitGoogleTest(&Argc, Argv);
  return RUN_ALL_TESTS();
}
