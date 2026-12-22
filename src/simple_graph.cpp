#include "simple_graph.h"

duck::SimpleGraph::SimpleGraph(int n, double p_add, double p_remove)
    : Graph(n), probability_add(p_add), probability_remove(p_remove) {
    for (int ii = 0; ii < num_nodes; ii++) {
        for (int jj = ii + 1; jj < num_nodes; jj++) {
            this->addEdge(ii, jj);
        }
    }
}

duck::SimpleGraph::SimpleGraph(const Graph& start, double p_add,
                               double p_remove)
    : Graph(start), probability_add(p_add), probability_remove(p_remove) {}

std::vector<std::pair<int, int>> duck::SimpleGraph::iterate() {
    return this->Graph::iterate(
        [this](int, int) { return this->probability_add; },
        [this](int, int) { return this->probability_remove; });
}
