#include "graph.h"

#include <algorithm>
#include <bit>
#include <cstdint>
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

// The same breadth-first search as shortestPaths(), but with every adjacency
// row stored as a bitset: a whole frontier is expanded with bitwise ORs, 64
// nodes per machine word. About n^3 / 64 operations instead of n^3; this is
// most of the work in every DependedIterationGraph iteration.
std::vector<std::vector<int>> duck::Graph::allShortestPaths() {
    const int n = num_nodes;
    const int words = (n + 63) / 64;
    auto bit = [](int node) { return uint64_t{1} << (node % 64); };

    std::vector<uint64_t> rows(static_cast<size_t>(n) * words, 0);
    for (auto [it, end] = boost::edges(graph); it != end; ++it) {
        int a = boost::source(*it, graph);
        int b = boost::target(*it, graph);
        rows[a * words + b / 64] |= bit(b);
        rows[b * words + a / 64] |= bit(a);
    }

    std::vector<std::vector<int>> distances(n, std::vector<int>(n, -1));
    std::vector<uint64_t> visited(words), frontier(words), next(words);
    for (int source = 0; source < n; source++) {
        std::fill(visited.begin(), visited.end(), 0);
        std::fill(frontier.begin(), frontier.end(), 0);
        visited[source / 64] = frontier[source / 64] = bit(source);
        distances[source][source] = 0;
        for (int distance = 1;; distance++) {
            std::fill(next.begin(), next.end(), 0);
            for (int ww = 0; ww < words; ww++) {
                for (uint64_t bits = frontier[ww]; bits; bits &= bits - 1) {
                    int node = ww * 64 + std::countr_zero(bits);
                    for (int kk = 0; kk < words; kk++) {
                        next[kk] |= rows[node * words + kk];
                    }
                }
            }
            bool found_any = false;
            for (int ww = 0; ww < words; ww++) {
                next[ww] &= ~visited[ww];
                visited[ww] |= next[ww];
                found_any = found_any or next[ww] != 0;
                for (uint64_t bits = next[ww]; bits; bits &= bits - 1) {
                    distances[source][ww * 64 + std::countr_zero(bits)] =
                        distance;
                }
            }
            if (!found_any) {
                break;
            }
            std::swap(frontier, next);
        }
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
