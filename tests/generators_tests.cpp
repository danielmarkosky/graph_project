#include <gtest/gtest.h>

#include <algorithm>

#include "../src/generators.h"

namespace {

// (num_nodes, num_edges): from a single node and trees up to complete graphs.
const std::vector<std::pair<int, int>> sizes = {
    {1, 0}, {2, 1}, {10, 9}, {10, 20}, {10, 45}, {50, 49}, {50, 300}};
const int repeats = 20;

void expect_valid(duck::Graph graph, int num_nodes, int num_edges) {
    EXPECT_EQ(graph.numOfNodes(), num_nodes);
    EXPECT_EQ(graph.numOfEdges(), num_edges);
    EXPECT_TRUE(graph.isConnected());
}

int max_degree(duck::Graph graph) {
    int result = 0;
    for (int ii = 0; ii < graph.numOfNodes(); ii++) {
        result = std::max(result, graph.degree(ii));
    }
    return result;
}

int edges_inside_groups(duck::Graph graph, int num_groups) {
    int n = graph.numOfNodes();
    int result = 0;
    for (int ii = 0; ii < n; ii++) {
        for (int jj = ii + 1; jj < n; jj++) {
            if (graph.hasEdge(ii, jj) and duck::community_of(ii, n, num_groups) ==
                                              duck::community_of(jj, n, num_groups)) {
                result++;
            }
        }
    }
    return result;
}

}  // namespace

TEST(GeneratorsTest, AllConnectedWithExactEdgeCount) {
    for (const auto& [n, m] : sizes) {
        for (int ii = 0; ii < repeats; ii++) {
            expect_valid(duck::random_graph(n, m), n, m);
            expect_valid(duck::star_graph(n, m), n, m);
            expect_valid(duck::preferential_attachment_graph(n, m), n, m);
            for (int groups : {1, 3}) {
                int k = std::min(groups, n);
                expect_valid(duck::community_graph(n, m, k, 0.0), n, m);
                expect_valid(duck::community_graph(n, m, k, 0.8), n, m);
                expect_valid(duck::clique_graph(n, m, k), n, m);
            }
        }
    }
}

TEST(GeneratorsTest, StarGraphHasHub) {
    duck::Graph star = duck::star_graph(10, 9);
    for (int ii = 1; ii < 10; ii++) {
        EXPECT_TRUE(star.hasEdge(0, ii));
        EXPECT_EQ(star.degree(ii), 1);
    }
    duck::Graph noisy_star = duck::star_graph(10, 20);
    EXPECT_EQ(noisy_star.degree(0), 9);
}

TEST(GeneratorsTest, PreferentialAttachmentHasBiggerHubsThanRandom) {
    int hubs = 0;
    int random = 0;
    for (int ii = 0; ii < 20; ii++) {
        hubs += max_degree(duck::preferential_attachment_graph(200, 400));
        random += max_degree(duck::random_graph(200, 400));
    }
    EXPECT_GT(hubs, 2 * random);
}

TEST(GeneratorsTest, CommunityOf) {
    EXPECT_EQ(duck::community_of(0, 10, 3), 0);
    EXPECT_EQ(duck::community_of(3, 10, 3), 0);
    EXPECT_EQ(duck::community_of(4, 10, 3), 1);
    EXPECT_EQ(duck::community_of(9, 10, 3), 2);
    for (int ii = 0; ii < 5; ii++) {
        EXPECT_EQ(duck::community_of(ii, 5, 5), ii);
    }
}

TEST(GeneratorsTest, CommunityGraphFractionInside) {
    // 30 nodes in 3 groups: 80 of 100 edges inside.
    EXPECT_EQ(edges_inside_groups(duck::community_graph(30, 100, 3, 0.8), 3),
              80);
    // Fraction 0 still needs a spanning tree in every group: 3 * 9 edges.
    EXPECT_EQ(edges_inside_groups(duck::community_graph(30, 100, 3, 0.0), 3),
              27);
}

TEST(GeneratorsTest, CliqueGraphFillsGroups) {
    // 3 groups of 4 nodes: 3 * 6 edges make them cliques, 2 edges join them.
    duck::Graph graph = duck::clique_graph(12, 20, 3);
    for (int ii = 0; ii < 12; ii++) {
        for (int jj = ii + 1; jj < 12; jj++) {
            if (duck::community_of(ii, 12, 3) == duck::community_of(jj, 12, 3)) {
                EXPECT_TRUE(graph.hasEdge(ii, jj));
            }
        }
    }
    EXPECT_EQ(edges_inside_groups(graph, 3), 18);
}

TEST(GeneratorsTest, RejectsBadArguments) {
    EXPECT_THROW(duck::random_graph(0, 0), std::invalid_argument);
    EXPECT_THROW(duck::random_graph(10, 8), std::invalid_argument);
    EXPECT_THROW(duck::star_graph(10, 46), std::invalid_argument);
    EXPECT_THROW(duck::community_graph(5, 4, 6, 0.5), std::invalid_argument);
    EXPECT_THROW(duck::community_graph(10, 9, 2, 1.5), std::invalid_argument);
}
