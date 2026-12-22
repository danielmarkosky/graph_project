#pragma once

#include "graph.h"

namespace duck {

// The model from the README: every existing edge disappears with probability
// p_remove, and a missing edge (ii, jj) appears with probability
// min(1, connection_strength / d^2), where d is the shortest-path distance
// between ii and jj. Nodes in different components never connect again.
class DependedIterationGraph : public duck::Graph {
   private:
    double probability_remove;
    double connection_strength;

   public:
    DependedIterationGraph(const Graph& start, double p_remove,
                           double connection_strength);
    using Graph::iterate;
    std::vector<std::pair<int, int>> iterate() override;
};

}  // namespace duck
