#pragma once

#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "graph.h"

namespace duck {

// Everything needed to set up one simulation: the starting graph and the model
// that changes it.
struct SimulationSettings {
    // Starting graph: one of structure_names(), see generators.h.
    std::string structure = "random";
    int num_nodes = 30;
    int num_edges = 60;
    int num_groups = 3;            // "communities" and "cliques" only
    double fraction_inside = 0.8;  // "communities" only

    // "distance": DependedIterationGraph, edges appear with c / d^2.
    // "simple": SimpleGraph, edges appear with a constant p_add.
    std::string model = "distance";
    double p_remove = 0.05;
    double strength = 0.05;  // "distance" only, the c in c / d^2
    double p_add = 0.05;     // "simple" only

    int max_iterations = 500;
};

// Accepted values of SimulationSettings::structure.
const std::vector<std::string>& structure_names();

// A new random starting graph. Throws std::invalid_argument for an unknown
// structure or sizes the generator rejects.
Graph start_graph(const SimulationSettings&);

// A new simulation on a new starting graph. Throws std::invalid_argument like
// start_graph(), and for an unknown model.
std::unique_ptr<Graph> make_simulation(const SimulationSettings&);

// The group of every node: its community for "communities" and "cliques", 0
// for the other structures.
std::vector<int> node_groups(const SimulationSettings&);

nlohmann::json settings_to_json(const SimulationSettings&);

// Iterates until the graph is disconnected or max_iterations is reached.
// Returns the number of iterations done.
int run_until_disconnected(Graph&, int max_iterations);

// Runs one simulation and records it: the starting graph, then the edges added
// and removed in every iteration. Stops when the graph is disconnected, unless
// keep_going, and always after settings.max_iterations.
nlohmann::json record_simulation(const SimulationSettings&, bool keep_going);

}  // namespace duck
