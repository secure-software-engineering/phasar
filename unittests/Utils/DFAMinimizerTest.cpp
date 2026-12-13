/******************************************************************************
 * Copyright (c) 2026 Fabian Schiebel.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Fabian Schiebel and others
 *****************************************************************************/

#include "phasar/Utils/DFAMinimizer.h"

#include "phasar/Utils/AdjacencyList.h"

#include "gtest/gtest.h"

TEST(DFAMinimizer, RootAndInteriorOccurrenceStayDistinct) {
  psr::AdjacencyList<int> Graph;
  using Traits = psr::GraphTraits<decltype(Graph)>;

  // Root(1) -> Mid(2) -> Leaf(3), and Mid -> Inner(1) -> Leaf2(3)
  // Root and Inner have the same label and out-degree, but Root is a source.
  const auto Root = Traits::addNode(Graph, 1);
  const auto Mid = Traits::addNode(Graph, 2);
  const auto Inner = Traits::addNode(Graph, 1);
  const auto Leaf = Traits::addNode(Graph, 3);
  const auto Leaf2 = Traits::addNode(Graph, 3);
  Traits::addRoot(Graph, Root);
  Traits::addEdge(Graph, Root, Leaf);
  Traits::addEdge(Graph, Mid, Inner);
  Traits::addEdge(Graph, Inner, Leaf2);
  Traits::addRoot(Graph, Mid);

  const auto Equiv = psr::minimizeGraph(Graph);
  EXPECT_NE(Equiv[Root], Equiv[Inner]);
  EXPECT_EQ(Equiv[Leaf], Equiv[Leaf2]);
}

TEST(DFAMinimizer, EquivalentRootsAreStillMerged) {
  psr::AdjacencyList<int> Graph;
  using Traits = psr::GraphTraits<decltype(Graph)>;

  const auto Root1 = Traits::addNode(Graph, 1);
  const auto Root2 = Traits::addNode(Graph, 1);
  const auto Leaf1 = Traits::addNode(Graph, 2);
  const auto Leaf2 = Traits::addNode(Graph, 2);
  Traits::addRoot(Graph, Root1);
  Traits::addRoot(Graph, Root2);
  Traits::addEdge(Graph, Root1, Leaf1);
  Traits::addEdge(Graph, Root2, Leaf2);

  const auto Equiv = psr::minimizeGraph(Graph);
  EXPECT_EQ(Equiv[Root1], Equiv[Root2]);
  EXPECT_EQ(Equiv[Leaf1], Equiv[Leaf2]);
}

int main(int Argc, char **Argv) {
  ::testing::InitGoogleTest(&Argc, Argv);
  return RUN_ALL_TESTS();
}
