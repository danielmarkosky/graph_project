#include <gtest/gtest.h>

#include <algorithm>

#include "../src/generators.h"
#include "../src/graph.h"

TEST(GraphTest, Constructor) {
    duck::Graph graph(10);
    EXPECT_EQ(graph.numOfEdges(), 0);
}

TEST(GraphTest, IsConnected) {
    duck::Graph graph(5);
    EXPECT_FALSE(graph.isConnected());
    nlohmann::json j = {{"num_nodes", 5},
                        {"edges", {{0, 1}, {1, 2}, {2, 3}, {3, 4}}}};
    duck::Graph graph2(j);
    EXPECT_TRUE(graph2.isConnected());
}

TEST(GraphTest, JsonConstructor) {
    nlohmann::json j = {{"num_nodes", 5},
                        {"edges", {{0, 1}, {1, 2}, {2, 3}, {3, 4}}}};
    duck::Graph graph(j);
    EXPECT_EQ(graph.numOfEdges(), 4);
    EXPECT_TRUE(graph.hasEdge(0, 1));
    EXPECT_TRUE(graph.hasEdge(1, 2));
    EXPECT_TRUE(graph.hasEdge(2, 3));
    EXPECT_TRUE(graph.hasEdge(3, 4));
    EXPECT_FALSE(graph.hasEdge(0, 2));
}

// TEST(GraphTest, ShortestPath) {
//        nlohmann::json j = {{"num_nodes", 5},
//                            {"edges", {{0, 1}, {1, 2}, {2, 3}, {3, 4}}}};
//        duck::Graph graph(j);
//        EXPECT_EQ(graph.shortestPath(0, 1), 1);
//        EXPECT_EQ(graph.shortestPath(0, 4), 4);
// }

TEST(GraphTest, GetJson) {
    nlohmann::json j = {{"num_nodes", 5},
                        {"edges", {{0, 1}, {1, 2}, {2, 3}, {3, 4}}}};
    duck::Graph graph(j);
    nlohmann::json j2 = graph.getJson();
    EXPECT_EQ(j2["num_nodes"], 5);
    EXPECT_EQ(j2["edges"].size(), 4);
}

TEST(GraphTest, JsonRoundTrip) {
    nlohmann::json j = {{"num_nodes", 5},
                        {"edges", {{0, 1}, {1, 2}, {2, 3}, {3, 4}}}};
    duck::Graph graph(duck::Graph(j).getJson());
    EXPECT_EQ(graph.numOfNodes(), 5);
    EXPECT_EQ(graph.numOfEdges(), 4);
    EXPECT_TRUE(graph.hasEdge(0, 1));
    EXPECT_TRUE(graph.hasEdge(3, 4));
    EXPECT_FALSE(graph.hasEdge(0, 2));
}

TEST(GraphTest, JsonRoundTripNoEdges) {
    nlohmann::json j = duck::Graph(3).getJson();
    EXPECT_EQ(j["edges"], nlohmann::json::array());
    duck::Graph graph(j);
    EXPECT_EQ(graph.numOfNodes(), 3);
    EXPECT_EQ(graph.numOfEdges(), 0);
}

TEST(GraphTest, JsonConstructorRejectsBadInput) {
    using json = nlohmann::json;
    EXPECT_THROW(duck::Graph(json{{"edges", json::array()}}), json::exception);
    EXPECT_THROW(duck::Graph(json{{"num_nodes", 3}}), json::exception);
    EXPECT_THROW(duck::Graph(json{{"num_nodes", -1}, {"edges", json::array()}}),
                 std::invalid_argument);
    EXPECT_THROW(duck::Graph(json{{"num_nodes", 3}, {"edges", {{0, 3}}}}),
                 std::out_of_range);
    EXPECT_THROW(duck::Graph(json{{"num_nodes", 3}, {"edges", {{0, 1, 2}}}}),
                 std::invalid_argument);
}

TEST(GraphTest, IterateWithPairRules) {
    // Build a star around node 0 from an empty graph.
    duck::Graph graph(5);
    auto changed_edges =
        graph.iterate([](int ii, int) { return ii == 0 ? 1.0 : 0.0; },
                      [](int, int) { return 0.0; });
    EXPECT_EQ(changed_edges.size(), 4);
    EXPECT_EQ(graph.numOfEdges(), 4);
    EXPECT_TRUE(graph.hasEdge(0, 4));
    EXPECT_FALSE(graph.hasEdge(1, 2));
    EXPECT_TRUE(graph.isConnected());

    // Cut node 4 off.
    graph.iterate([](int, int) { return 0.0; },
                  [](int, int jj) { return jj == 4 ? 1.0 : 0.0; });
    EXPECT_EQ(graph.numOfEdges(), 3);
    EXPECT_FALSE(graph.hasEdge(0, 4));
    EXPECT_FALSE(graph.isConnected());
}

TEST(GraphTest, IterateRulesSeeGraphBeforeIteration) {
    // If edges were changed while the rules are evaluated, only the first
    // pair would be added.
    duck::Graph graph(5);
    graph.iterate(
        [&graph](int, int) { return graph.numOfEdges() == 0 ? 1.0 : 0.0; },
        [](int, int) { return 0.0; });
    EXPECT_EQ(graph.numOfEdges(), 10);
}

TEST(GraphTest, EdgeListConstructor) {
    duck::Graph graph(4, {{0, 1}, {1, 2}});
    EXPECT_EQ(graph.numOfNodes(), 4);
    EXPECT_EQ(graph.numOfEdges(), 2);
    EXPECT_TRUE(graph.hasEdge(1, 0));
    EXPECT_FALSE(graph.hasEdge(2, 3));
    EXPECT_THROW(duck::Graph(3, {{0, 3}}), std::out_of_range);
    EXPECT_THROW(duck::Graph(3, {{1, 1}}), std::invalid_argument);
}

TEST(GraphTest, Degree) {
    duck::Graph graph(4, {{0, 1}, {0, 2}, {0, 3}});
    EXPECT_EQ(graph.degree(0), 3);
    EXPECT_EQ(graph.degree(1), 1);
}

TEST(GraphTest, ShortestPaths) {
    // Path 0 - 1 - 2 - 3, and 4 on its own.
    duck::Graph graph(5, {{0, 1}, {1, 2}, {2, 3}});
    EXPECT_EQ(graph.shortestPaths(0), std::vector<int>({0, 1, 2, 3, -1}));
    EXPECT_EQ(graph.shortestPaths(4), std::vector<int>({-1, -1, -1, -1, 0}));
    auto distances = graph.allShortestPaths();
    EXPECT_EQ(distances[3][1], 2);
    EXPECT_EQ(distances[1][3], 2);
    EXPECT_EQ(distances[4][4], 0);
    EXPECT_THROW(graph.shortestPaths(5), std::out_of_range);
}

TEST(GraphTest, AllShortestPathsMatchesSingleSource) {
    // allShortestPaths() packs 64 nodes per word, so try sizes around that.
    for (int n : {1, 2, 63, 64, 65, 130}) {
        int max_edges = n * (n - 1) / 2;
        std::vector<duck::Graph> graphs = {
            duck::random_graph(n, n - 1),
            duck::random_graph(n, std::min(3 * n, max_edges)),
            duck::random_graph(n, max_edges), duck::Graph(n)};
        // Two separate paths: nodes in different halves can't reach each other.
        std::vector<std::pair<int, int>> two_paths;
        for (int ii = 0; ii + 1 < n; ii++) {
            if (ii + 1 != n / 2) {
                two_paths.push_back({ii, ii + 1});
            }
        }
        graphs.push_back(duck::Graph(n, two_paths));
        for (auto& graph : graphs) {
            auto all = graph.allShortestPaths();
            for (int ii = 0; ii < n; ii++) {
                EXPECT_EQ(all[ii], graph.shortestPaths(ii)) << "n = " << n;
            }
        }
    }
}

TEST(GraphTest, ShortestPathsTakesShortcut) {
    // Ring of 6 nodes: the far side is reached both ways round.
    duck::Graph graph(6, {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 0}});
    EXPECT_EQ(graph.shortestPaths(0), std::vector<int>({0, 1, 2, 3, 2, 1}));
}
