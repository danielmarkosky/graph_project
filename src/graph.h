#pragma once

#include <boost/graph/adjacency_matrix.hpp>
#include <boost/graph/connected_components.hpp>
#include <boost/graph/graph_traits.hpp>
#include <functional>
#include <iostream>
#include <nlohmann/json.hpp>
#include <vector>

namespace duck {

class Graph {
   public:
    // Probability (0 to 1) that the pair of nodes (ii, jj), ii < jj, changes
    // state in one iteration.
    typedef std::function<double(int, int)> EdgeProbability;

   protected:
    boost::adjacency_matrix<boost::undirectedS> graph;
    int num_nodes;
    void addEdge(int, int);
    void removeEdge(int, int);

   public:
    Graph() = delete;
    explicit Graph(int);
    Graph(int, const std::vector<std::pair<int, int>>& edges);
    explicit Graph(const nlohmann::json&);
    int numOfNodes();
    int numOfEdges();
    int degree(int);
    virtual std::vector<std::pair<int, int>> iterate();
    // One iteration: p_add is asked for every missing edge, p_remove for every
    // existing one. Returns the edges that changed.
    std::vector<std::pair<int, int>> iterate(const EdgeProbability& p_add,
                                             const EdgeProbability& p_remove);
    bool isConnected();
    bool hasEdge(int, int);
    // Number of edges on the shortest path from node to every node, or -1 if
    // there is no path.
    std::vector<int> shortestPaths(int node);
    // shortestPaths() for every node: result[ii][jj] is the distance ii -> jj.
    std::vector<std::vector<int>> allShortestPaths();
    nlohmann::json getJson();
    virtual ~Graph() = default;
};

}  // namespace duck