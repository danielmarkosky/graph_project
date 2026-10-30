#include <gtest/gtest.h>

#include <set>

#include "../src/simulation.h"

TEST(SimulationTest, EveryStructureMakesAConnectedStart) {
    duck::SimulationSettings settings;
    for (const auto& structure : duck::structure_names()) {
        settings.structure = structure;
        duck::Graph graph = duck::start_graph(settings);
        EXPECT_EQ(graph.numOfNodes(), settings.num_nodes) << structure;
        EXPECT_EQ(graph.numOfEdges(), settings.num_edges) << structure;
        EXPECT_TRUE(graph.isConnected()) << structure;
    }
}

TEST(SimulationTest, RejectsUnknownNames) {
    duck::SimulationSettings settings;
    settings.structure = "triangle";
    EXPECT_THROW(duck::start_graph(settings), std::invalid_argument);
    settings.structure = "star";
    settings.model = "gravity";
    EXPECT_THROW(duck::make_simulation(settings), std::invalid_argument);
}

TEST(SimulationTest, NodeGroups) {
    duck::SimulationSettings settings;
    settings.num_nodes = 6;
    settings.num_groups = 3;
    settings.structure = "cliques";
    EXPECT_EQ(duck::node_groups(settings), std::vector<int>({0, 0, 1, 1, 2, 2}));
    settings.structure = "star";
    EXPECT_EQ(duck::node_groups(settings), std::vector<int>(6, 0));
}

TEST(SimulationTest, RunUntilDisconnected) {
    duck::SimulationSettings settings;
    settings.p_remove = 1;
    auto graph = duck::make_simulation(settings);
    EXPECT_EQ(duck::run_until_disconnected(*graph, 100), 1);

    settings.p_remove = 0;
    graph = duck::make_simulation(settings);
    EXPECT_EQ(duck::run_until_disconnected(*graph, 100), 100);
}

TEST(SimulationTest, RecordingReplaysToTheSameEdges) {
    duck::SimulationSettings settings;
    settings.max_iterations = 50;
    settings.p_remove = 0.1;
    settings.strength = 0.1;
    nlohmann::json recording = duck::record_simulation(settings, true);
    EXPECT_EQ(recording["num_nodes"], settings.num_nodes);
    EXPECT_EQ(recording["groups"].size(), settings.num_nodes);
    EXPECT_EQ(recording["iterations"].size(), 50);

    std::set<std::pair<int, int>> edges;
    auto key = [](const nlohmann::json& edge) {
        int a = edge[0], b = edge[1];
        return std::make_pair(std::min(a, b), std::max(a, b));
    };
    for (const auto& edge : recording["start_edges"]) {
        edges.insert(key(edge));
    }
    EXPECT_EQ(edges.size(), settings.num_edges);
    for (const auto& iteration : recording["iterations"]) {
        for (const auto& edge : iteration["added"]) {
            EXPECT_TRUE(edges.insert(key(edge)).second);
        }
        for (const auto& edge : iteration["removed"]) {
            EXPECT_EQ(edges.erase(key(edge)), 1);
        }
    }
}

TEST(SimulationTest, RecordingStopsWhenDisconnected) {
    duck::SimulationSettings settings;
    settings.p_remove = 1;
    nlohmann::json recording = duck::record_simulation(settings, false);
    ASSERT_EQ(recording["iterations"].size(), 1);
    EXPECT_EQ(recording["iterations"][0]["removed"].size(), settings.num_edges);
    EXPECT_FALSE(recording["iterations"][0]["connected"]);
}
