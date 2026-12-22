#pragma once

#include "graph.h"

namespace duck {

// Random graph generators. Every generator returns a connected graph with
// exactly num_edges edges, so different structures can be compared at the same
// density. They throw std::invalid_argument if num_nodes < 1, if num_edges is
// below num_nodes - 1 (too few for a connected graph) or above
// num_nodes * (num_nodes - 1) / 2, or if another parameter is out of range.

// A uniformly random spanning tree plus uniformly random extra edges.
Graph random_graph(int num_nodes, int num_edges);

// A star around node 0 plus uniformly random edges between the other nodes.
Graph star_graph(int num_nodes, int num_edges);

// Preferential attachment (Barabasi-Albert style): every new node connects to
// an existing node chosen with probability proportional to its degree, then the
// remaining edges join two nodes chosen the same way. Produces a few big hubs.
// In very dense graphs, the last edges are added uniformly at random.
Graph preferential_attachment_graph(int num_nodes, int num_edges);

// Stochastic block model with a fixed edge count: nodes are split into
// num_groups groups of (almost) equal size, see community_of(), and about
// fraction_inside of the edges are inside groups. Every group is connected
// inside and the groups are joined by at least num_groups - 1 edges, so the
// fraction is matched as closely as that and the group sizes allow.
Graph community_graph(int num_nodes, int num_edges, int num_groups,
                      double fraction_inside);

// community_graph() with as many edges inside groups as possible: the groups
// become cliques once there are enough edges, and they are joined by as few
// edges as possible.
Graph clique_graph(int num_nodes, int num_edges, int num_groups);

// The group of node in community_graph() and clique_graph(): groups are
// consecutive ranges of nodes.
int community_of(int node, int num_nodes, int num_groups);

}  // namespace duck
