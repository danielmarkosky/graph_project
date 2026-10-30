#include <gtest/gtest.h>

#include "../src/depended_iteration_graph.h"

TEST(DependedIterationGraphTest, NothingChangesWithZeroProbabilities) {
    duck::Graph start(4, {{0, 1}, {1, 2}, {2, 3}});
    duck::DependedIterationGraph graph(start, 0, 0);
    EXPECT_EQ(graph.iterate().size(), 0);
    EXPECT_EQ(graph.numOfEdges(), 3);
}

TEST(DependedIterationGraphTest, RemovesEverythingWithRemoveOne) {
    duck::Graph start(4, {{0, 1}, {1, 2}, {2, 3}});
    duck::DependedIterationGraph graph(start, 1, 0);
    EXPECT_EQ(graph.iterate().size(), 3);
    EXPECT_EQ(graph.numOfEdges(), 0);
}

TEST(DependedIterationGraphTest, AddsByDistance) {
    // Path 0 - 1 - 2 - 3 with strength 4: pairs at distance 2 get 4 / 2^2 = 1,
    // the pair (0, 3) at distance 3 gets 4 / 3^2 < 1.
    duck::Graph start(4, {{0, 1}, {1, 2}, {2, 3}});
    int added_far = 0;
    const int tries = 2000;
    for (int ii = 0; ii < tries; ii++) {
        duck::DependedIterationGraph graph(start, 0, 4);
        graph.iterate();
        EXPECT_TRUE(graph.hasEdge(0, 2));
        EXPECT_TRUE(graph.hasEdge(1, 3));
        added_far += graph.hasEdge(0, 3);
    }
    EXPECT_NEAR(added_far / static_cast<double>(tries), 4.0 / 9.0, 0.05);
}

TEST(DependedIterationGraphTest, ProbabilityIsCappedAtOne) {
    // Strength 9 gives 9 / 2^2 > 1 and 9 / 3^2 = 1: every pair connects.
    duck::Graph start(4, {{0, 1}, {1, 2}, {2, 3}});
    duck::DependedIterationGraph graph(start, 0, 9);
    graph.iterate();
    EXPECT_EQ(graph.numOfEdges(), 6);
}

TEST(DependedIterationGraphTest, ComponentsNeverReconnect) {
    duck::Graph start(4, {{0, 1}, {2, 3}});
    duck::DependedIterationGraph graph(start, 0, 1000);
    for (int ii = 0; ii < 10; ii++) {
        graph.iterate();
    }
    EXPECT_EQ(graph.numOfEdges(), 2);
    EXPECT_FALSE(graph.isConnected());
}
