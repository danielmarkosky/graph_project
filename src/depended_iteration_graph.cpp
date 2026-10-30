#include "depended_iteration_graph.h"

#include <algorithm>

duck::DependedIterationGraph::DependedIterationGraph(const Graph& start,
                                                     double p_remove,
                                                     double connection_strength)
    : Graph(start),
      probability_remove(p_remove),
      connection_strength(connection_strength) {}

std::vector<std::pair<int, int>> duck::DependedIterationGraph::iterate() {
    // Distances are measured once, on the graph before this iteration.
    std::vector<std::vector<int>> distances = this->allShortestPaths();
    return this->Graph::iterate(
        [this, &distances](int ii, int jj) {
            if (distances[ii][jj] < 0) {
                return 0.0;
            }
            double d = distances[ii][jj];
            return std::min(1.0, this->connection_strength / (d * d));
        },
        [this](int, int) { return this->probability_remove; });
}
