#include "simulation.h"

#include <algorithm>
#include <stdexcept>

#include "depended_iteration_graph.h"
#include "generators.h"
#include "simple_graph.h"

const std::vector<std::string>& duck::structure_names() {
    static const std::vector<std::string> names = {
        "random", "star", "preferential", "communities", "cliques"};
    return names;
}

duck::Graph duck::start_graph(const SimulationSettings& s) {
    if (s.structure == "random") {
        return duck::random_graph(s.num_nodes, s.num_edges);
    }
    if (s.structure == "star") {
        return duck::star_graph(s.num_nodes, s.num_edges);
    }
    if (s.structure == "preferential") {
        return duck::preferential_attachment_graph(s.num_nodes, s.num_edges);
    }
    if (s.structure == "communities") {
        return duck::community_graph(s.num_nodes, s.num_edges, s.num_groups,
                                     s.fraction_inside);
    }
    if (s.structure == "cliques") {
        return duck::clique_graph(s.num_nodes, s.num_edges, s.num_groups);
    }
    throw std::invalid_argument("unknown structure: " + s.structure);
}

std::unique_ptr<duck::Graph> duck::make_simulation(
    const SimulationSettings& s) {
    if (s.model == "distance") {
        return std::make_unique<duck::DependedIterationGraph>(
            start_graph(s), s.p_remove, s.strength);
    }
    if (s.model == "simple") {
        return std::make_unique<duck::SimpleGraph>(start_graph(s), s.p_add,
                                                   s.p_remove);
    }
    throw std::invalid_argument("unknown model: " + s.model);
}

std::vector<int> duck::node_groups(const SimulationSettings& s) {
    std::vector<int> groups(s.num_nodes, 0);
    if (s.structure == "communities" or s.structure == "cliques") {
        for (int ii = 0; ii < s.num_nodes; ii++) {
            groups[ii] = duck::community_of(ii, s.num_nodes, s.num_groups);
        }
    }
    return groups;
}

nlohmann::json duck::settings_to_json(const SimulationSettings& s) {
    return {{"structure", s.structure},
            {"num_nodes", s.num_nodes},
            {"num_edges", s.num_edges},
            {"num_groups", s.num_groups},
            {"fraction_inside", s.fraction_inside},
            {"model", s.model},
            {"p_remove", s.p_remove},
            {"strength", s.strength},
            {"p_add", s.p_add},
            {"max_iterations", s.max_iterations}};
}

int duck::run_until_disconnected(Graph& graph, int max_iterations) {
    int iter = 0;
    while (iter < max_iterations and graph.isConnected()) {
        graph.iterate();
        iter++;
    }
    return iter;
}

nlohmann::json duck::record_simulation(const SimulationSettings& s,
                                       bool keep_going) {
    std::unique_ptr<Graph> graph = duck::make_simulation(s);
    nlohmann::json recording = {
        {"settings", duck::settings_to_json(s)},
        {"num_nodes", graph->numOfNodes()},
        {"groups", duck::node_groups(s)},
        {"start_edges", graph->getJson()["edges"]},
        {"iterations", nlohmann::json::array()}};
    for (int iter = 0; iter < s.max_iterations and
                       (keep_going or graph->isConnected());
         iter++) {
        nlohmann::json added = nlohmann::json::array();
        nlohmann::json removed = nlohmann::json::array();
        for (const auto& [ii, jj] : graph->iterate()) {
            (graph->hasEdge(ii, jj) ? added : removed).push_back({ii, jj});
        }
        recording["iterations"].push_back(
            {{"added", added},
             {"removed", removed},
             {"connected", graph->isConnected()}});
    }
    return recording;
}
