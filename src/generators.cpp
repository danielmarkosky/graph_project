#include "generators.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>

#include "utils.h"

namespace {

typedef std::pair<int, int> Edge;

long long max_edges(long long num_nodes) {
    return num_nodes * (num_nodes - 1) / 2;
}

void check_sizes(int num_nodes, int num_edges) {
    if (num_nodes < 1) {
        throw std::invalid_argument("num_nodes must be at least 1");
    }
    if (num_edges < num_nodes - 1) {
        throw std::invalid_argument(
            "a connected graph needs at least num_nodes - 1 edges");
    }
    if (num_edges > max_edges(num_nodes)) {
        throw std::invalid_argument("too many edges, the maximum is " +
                                    std::to_string(max_edges(num_nodes)));
    }
}

// Edges of a graph being generated, with O(1) lookup.
struct EdgeSet {
    int num_nodes;
    std::vector<bool> adjacent;
    std::vector<Edge> edges;
    // Every node appears here once per edge it has, so picking a uniformly
    // random element picks a node with probability proportional to its degree.
    std::vector<int> endpoints;

    explicit EdgeSet(int n)
        : num_nodes(n), adjacent(static_cast<size_t>(n) * n, false) {}

    bool has(int ii, int jj) const {
        return adjacent[static_cast<size_t>(ii) * num_nodes + jj];
    }

    // Returns false, and changes nothing, for self-loops and existing edges.
    bool add(int ii, int jj) {
        if (ii == jj or has(ii, jj)) {
            return false;
        }
        adjacent[static_cast<size_t>(ii) * num_nodes + jj] = true;
        adjacent[static_cast<size_t>(jj) * num_nodes + ii] = true;
        edges.push_back({ii, jj});
        endpoints.push_back(ii);
        endpoints.push_back(jj);
        return true;
    }
};

std::vector<int> range(int begin, int end) {
    std::vector<int> nodes(end - begin);
    std::iota(nodes.begin(), nodes.end(), begin);
    return nodes;
}

int random_element(const std::vector<int>& elements) {
    return elements[duck::random_int(0, elements.size() - 1)];
}

// Uniformly random spanning tree on the given nodes, decoded from a random
// Pruefer sequence.
void add_random_tree(EdgeSet& edges, const std::vector<int>& nodes) {
    int n = nodes.size();
    if (n < 2) {
        return;
    }
    std::vector<int> pruefer(n - 2);
    for (int& x : pruefer) {
        x = duck::random_int(0, n - 1);
    }
    std::vector<int> degree(n, 1);
    for (int x : pruefer) {
        degree[x]++;
    }
    std::set<int> leaves;
    for (int ii = 0; ii < n; ii++) {
        if (degree[ii] == 1) {
            leaves.insert(ii);
        }
    }
    for (int x : pruefer) {
        int leaf = *leaves.begin();
        leaves.erase(leaves.begin());
        edges.add(nodes[leaf], nodes[x]);
        if (--degree[x] == 1) {
            leaves.insert(x);
        }
    }
    edges.add(nodes[*leaves.begin()], nodes[*std::next(leaves.begin())]);
}

// Adds count edges proposed by sample() and accepted by allowed(); proposals
// that are not allowed or already exist are retried. If that keeps failing
// (when the graph is nearly full), the rest are uniformly random missing pairs
// accepted by allowed().
void add_sampled_edges(EdgeSet& edges, long long count,
                       const std::function<Edge()>& sample,
                       const std::function<bool(int, int)>& allowed) {
    const int max_failures = 1000;
    int failures = 0;
    while (count > 0 and failures < max_failures) {
        auto [ii, jj] = sample();
        if (allowed(ii, jj) and edges.add(ii, jj)) {
            count--;
            failures = 0;
        } else {
            failures++;
        }
    }
    if (count == 0) {
        return;
    }
    std::vector<Edge> missing;
    for (int ii = 0; ii < edges.num_nodes; ii++) {
        for (int jj = ii + 1; jj < edges.num_nodes; jj++) {
            if (allowed(ii, jj) and !edges.has(ii, jj)) {
                missing.push_back({ii, jj});
            }
        }
    }
    if (static_cast<long long>(missing.size()) < count) {
        throw std::logic_error("not enough missing edges to add");
    }
    std::shuffle(missing.begin(), missing.end(), duck::random_engine());
    for (long long ii = 0; ii < count; ii++) {
        edges.add(missing[ii].first, missing[ii].second);
    }
}

Edge random_pair(int min, int max) {
    return {duck::random_int(min, max), duck::random_int(min, max)};
}

bool anything(int, int) { return true; }

}  // namespace

duck::Graph duck::random_graph(int num_nodes, int num_edges) {
    check_sizes(num_nodes, num_edges);
    EdgeSet edges(num_nodes);
    add_random_tree(edges, range(0, num_nodes));
    add_sampled_edges(
        edges, num_edges - (num_nodes - 1),
        [num_nodes] { return random_pair(0, num_nodes - 1); }, anything);
    return Graph(num_nodes, edges.edges);
}

duck::Graph duck::star_graph(int num_nodes, int num_edges) {
    check_sizes(num_nodes, num_edges);
    EdgeSet edges(num_nodes);
    for (int ii = 1; ii < num_nodes; ii++) {
        edges.add(0, ii);
    }
    add_sampled_edges(
        edges, num_edges - (num_nodes - 1),
        [num_nodes] { return random_pair(1, num_nodes - 1); }, anything);
    return Graph(num_nodes, edges.edges);
}

duck::Graph duck::preferential_attachment_graph(int num_nodes,
                                                int num_edges) {
    check_sizes(num_nodes, num_edges);
    EdgeSet edges(num_nodes);
    for (int node = 1; node < num_nodes; node++) {
        int target = node == 1 ? 0 : random_element(edges.endpoints);
        edges.add(node, target);
    }
    add_sampled_edges(
        edges, num_edges - (num_nodes - 1),
        [&edges] {
            return Edge{random_element(edges.endpoints),
                        random_element(edges.endpoints)};
        },
        anything);
    return Graph(num_nodes, edges.edges);
}

int duck::community_of(int node, int num_nodes, int num_groups) {
    return static_cast<long long>(node) * num_groups / num_nodes;
}

duck::Graph duck::community_graph(int num_nodes, int num_edges, int num_groups,
                                  double fraction_inside) {
    check_sizes(num_nodes, num_edges);
    if (num_groups < 1 or num_groups > num_nodes) {
        throw std::invalid_argument("num_groups must be between 1 and num_nodes");
    }
    if (fraction_inside < 0 or fraction_inside > 1) {
        throw std::invalid_argument("fraction_inside must be between 0 and 1");
    }

    std::vector<std::vector<int>> groups(num_groups);
    for (int node = 0; node < num_nodes; node++) {
        groups[community_of(node, num_nodes, num_groups)].push_back(node);
    }
    long long max_inside = 0;
    for (const auto& group : groups) {
        max_inside += max_edges(group.size());
    }
    long long max_between = max_edges(num_nodes) - max_inside;

    // A spanning tree in every group (num_nodes - num_groups edges inside) and
    // a tree of bridges between the groups (num_groups - 1 edges between) make
    // the graph connected. Both bounds are always satisfiable.
    long long min_inside = std::max<long long>(num_nodes - num_groups,
                                               num_edges - max_between);
    long long max_inside_possible =
        std::min<long long>(max_inside, num_edges - (num_groups - 1));
    long long inside = std::clamp<long long>(
        std::llround(fraction_inside * num_edges), min_inside,
        max_inside_possible);

    EdgeSet edges(num_nodes);
    for (const auto& group : groups) {
        add_random_tree(edges, group);
    }
    EdgeSet bridges(num_groups);
    add_random_tree(bridges, range(0, num_groups));
    for (const auto& [aa, bb] : bridges.edges) {
        edges.add(random_element(groups[aa]), random_element(groups[bb]));
    }

    auto same_group = [num_nodes, num_groups](int ii, int jj) {
        return community_of(ii, num_nodes, num_groups) ==
               community_of(jj, num_nodes, num_groups);
    };
    add_sampled_edges(
        edges, inside - (num_nodes - num_groups),
        [&] {
            int ii = duck::random_int(0, num_nodes - 1);
            const auto& group = groups[community_of(ii, num_nodes, num_groups)];
            return Edge{ii, random_element(group)};
        },
        same_group);
    add_sampled_edges(
        edges, (num_edges - inside) - (num_groups - 1),
        [num_nodes] { return random_pair(0, num_nodes - 1); },
        [&same_group](int ii, int jj) { return !same_group(ii, jj); });
    return Graph(num_nodes, edges.edges);
}

duck::Graph duck::clique_graph(int num_nodes, int num_edges, int num_groups) {
    return duck::community_graph(num_nodes, num_edges, num_groups, 1.0);
}
