#include "graph.h"

#include <stdexcept>

#include "utils.h"

namespace {

int num_nodes_from_json(const nlohmann::json& j) {
    int n = j.at("num_nodes").get<int>();
    if (n < 0) {
        throw std::invalid_argument("num_nodes must not be negative");
    }
    return n;
}

}  // namespace

duck::Graph::Graph(int n) : graph(n), num_nodes(n) {}

// Throws nlohmann::json::exception if "num_nodes" or "edges" is missing or has
// the wrong type, and std::invalid_argument / std::out_of_range for bad values.
duck::Graph::Graph(const nlohmann::json& j) : Graph(num_nodes_from_json(j)) {
    for (const auto& edge : j.at("edges")) {
        if (edge.size() != 2) {
            throw std::invalid_argument("edge must have exactly 2 nodes: " +
                                        edge.dump());
        }
        int ii = edge.at(0).get<int>();
        int jj = edge.at(1).get<int>();
        if (ii < 0 or ii >= num_nodes or jj < 0 or jj >= num_nodes) {
            throw std::out_of_range("edge node out of range: " + edge.dump());
        }
        this->addEdge(ii, jj);
    }
}

// TODO Error handling
void duck::Graph::addEdge(int ii, int jj) { boost::add_edge(ii, jj, graph); }

// TODO Error handling
void duck::Graph::removeEdge(int ii, int jj) {
    boost::remove_edge(ii, jj, graph);
}

bool duck::Graph::isConnected() {
    std::vector<int> component(num_nodes);
    int num_components = boost::connected_components(graph, &component[0]);
    return num_components == 1;
}

std::vector<std::pair<int, int>> duck::Graph::iterate() { return {}; }

std::vector<std::pair<int, int>> duck::Graph::iterate(
    const std::function<bool()>& rule_to_add,
    const std::function<bool()>& rule_to_remove) {
    std::vector<std::pair<int, int>> change_edges;
    for (int ii = 0; ii < this->num_nodes; ii++) {
        for (int jj = ii + 1; jj < this->num_nodes; jj++) {
            if ((this->hasEdge(ii, jj) and rule_to_remove()) or
                (!this->hasEdge(ii, jj) and rule_to_add())) {
                change_edges.push_back({ii, jj});
            }
        }
    }
    for (const auto& edge : change_edges) {
        if (this->hasEdge(edge.first, edge.second)) {
            this->removeEdge(edge.first, edge.second);
        } else {
            this->addEdge(edge.first, edge.second);
        }
    }
    return change_edges;
}

std::vector<std::pair<int, int>> duck::Graph::iterate(
    const RulesMap& rules_to_add, const RulesMap& rules_to_remove) {
    std::vector<std::pair<int, int>> change_edges;
    for (int ii = 0; ii < this->num_nodes; ii++) {
        for (int jj = ii + 1; jj < this->num_nodes; jj++) {
            if ((this->hasEdge(ii, jj) and rules_to_remove.at(ii).at(jj)()) or
                (!this->hasEdge(ii, jj) and rules_to_add.at(ii).at(jj)())) {
                change_edges.push_back({ii, jj});
            }
        }
    }
    for (const auto& edge : change_edges) {
        if (this->hasEdge(edge.first, edge.second)) {
            this->removeEdge(edge.first, edge.second);
        } else {
            this->addEdge(edge.first, edge.second);
        }
    }
    return change_edges;
}

int duck::Graph::numOfNodes() { return num_nodes; }

int duck::Graph::numOfEdges() { return boost::num_edges(graph); }

bool duck::Graph::hasEdge(int ii, int jj) {
    return boost::edge(ii, jj, graph).second;
}

std::vector<int> duck::Graph::shortestPaths(int node) {
    // TODO !!! This is not the best way to do this
    return {};
}

nlohmann::json duck::Graph::getJson() {
    typedef boost::graph_traits<boost::adjacency_matrix<boost::undirectedS>>::
        edge_iterator EdgeIterator;

    nlohmann::json j;
    j["num_nodes"] = num_nodes;
    j["edges"] = nlohmann::json::array();
    std::pair<EdgeIterator, EdgeIterator> edgePair = boost::edges(graph);
    for (EdgeIterator ei = edgePair.first; ei != edgePair.second; ++ei) {
        j["edges"].push_back({source(*ei, graph), target(*ei, graph)});
    }
    return j;
}
