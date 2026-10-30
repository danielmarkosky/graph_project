#include "graph.h"

#include <queue>
#include <stdexcept>
#include <string>

#include "utils.h"

namespace {

int num_nodes_from_json(const nlohmann::json& j) {
    int n = j.at("num_nodes").get<int>();
    if (n < 0) {
        throw std::invalid_argument("num_nodes must not be negative");
    }
    return n;
}

std::vector<std::pair<int, int>> edges_from_json(const nlohmann::json& j) {
    std::vector<std::pair<int, int>> edges;
    for (const auto& edge : j.at("edges")) {
        if (edge.size() != 2) {
            throw std::invalid_argument("edge must have exactly 2 nodes: " +
                                        edge.dump());
        }
        edges.push_back({edge.at(0).get<int>(), edge.at(1).get<int>()});
    }
    return edges;
}

}  // namespace

duck::Graph::Graph(int n) : graph(n), num_nodes(n) {}

// Throws std::out_of_range for a node outside [0, n) and std::invalid_argument
// for a self-loop.
duck::Graph::Graph(int n, const std::vector<std::pair<int, int>>& edges)
    : Graph(n) {
    for (const auto& [ii, jj] : edges) {
        if (ii < 0 or ii >= num_nodes or jj < 0 or jj >= num_nodes) {
            throw std::out_of_range("edge node out of range: " +
                                    std::to_string(ii) + ", " +
                                    std::to_string(jj));
        }
        if (ii == jj) {
            throw std::invalid_argument("self-loop: " + std::to_string(ii));
        }
        this->addEdge(ii, jj);
    }
}

// Throws nlohmann::json::exception if "num_nodes" or "edges" is missing or has
// the wrong type, and std::invalid_argument / std::out_of_range for bad values.
duck::Graph::Graph(const nlohmann::json& j)
    : Graph(num_nodes_from_json(j), edges_from_json(j)) {}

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

// All probabilities are evaluated on the graph as it was before this iteration;
// the changes are applied afterwards, all at once.
std::vector<std::pair<int, int>> duck::Graph::iterate(
    const EdgeProbability& p_add, const EdgeProbability& p_remove) {
    std::vector<std::pair<int, int>> change_edges;
    for (int ii = 0; ii < this->num_nodes; ii++) {
        for (int jj = ii + 1; jj < this->num_nodes; jj++) {
            const EdgeProbability& p =
                this->hasEdge(ii, jj) ? p_remove : p_add;
            if (duck::chance_with_probability(p(ii, jj))) {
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

int duck::Graph::degree(int node) { return boost::out_degree(node, graph); }

// Breadth-first search: edges have no weights, so the first time a node is
// reached is along a shortest path.
std::vector<int> duck::Graph::shortestPaths(int node) {
    std::vector<int> distances(num_nodes, -1);
    std::queue<int> queue;
    distances.at(node) = 0;
    queue.push(node);
    while (!queue.empty()) {
        int current = queue.front();
        queue.pop();
        for (auto [it, end] = boost::adjacent_vertices(current, graph);
             it != end; ++it) {
            int next = *it;
            if (distances[next] < 0) {
                distances[next] = distances[current] + 1;
                queue.push(next);
            }
        }
    }
    return distances;
}

std::vector<std::vector<int>> duck::Graph::allShortestPaths() {
    std::vector<std::vector<int>> distances;
    for (int ii = 0; ii < num_nodes; ii++) {
        distances.push_back(this->shortestPaths(ii));
    }
    return distances;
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
