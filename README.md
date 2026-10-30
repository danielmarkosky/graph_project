# Graph project

## Idea
The idea for this project is basically: "if we start with some connected graph, and then we edit that graph (removing or/and adding edges) depending on some function, how does the graph behave?". 

## Idea some more
This project aims at showcasing author's coding abilities (yeah). Due to the fact that the sudoku solver is overrated (imo) I - the author - decided to do something different.

## Inspiration
Yuval Noah Harari's book "Nexus" proposes a very interesting idea: Political systems can be looked at as different kinds of information networks. (best popular science book ever btw) For example dictatorship would be a centralized starlike network, while democracy would be a decentralized one. The question is: which is stronger? That's basically the idea for this project (plus some math fun).

## A little bit more accurate
(IN MY OPINION) A good thing to do looking at a political system - graph representation of - is to ask if graph is connected or not. The house divided will not survive (sorry for that) so it is important to keep our society connected. The idea is that every vertex in graph is an entity of voice (What I mean by that is a person, a party, a group of people, a newspaper, a bot on instagram.*) and an edge is some kind of chanel between those entities (For example a person reading a newspaper or a bot learning on text from a reddit thread). Now we have a graph. Let's check which kind of graph will survive the most. Let's do iterations in which edges will appear and disappear depending on some function. The question is - which function would be a pleasant way to decide if an edge should be removed? Welllll let's do it at random with some probability depended on some constant we will call 'strength of connections'. And what about adding edges? Wwweeeelllllllllllll let's do it at random with probability depended on some constant and the shortest path between those two vertices (It kinda make sens. If person A knows person B, and person B knows person C, and person C knows person D, it seems plausible that A and C are going to meet faster than A and D). Let's say that the probability of adding an edge between two verticies is c/(d^2), where c is some constant (how should I know) and d is the shortest path between those two vertices. Why d squared, you may ask. Well, Newton had it squared so why not?

* This is a very interesting topic, read "Nexus", it's amazing.

## Some reflections
I don't believe it's an original idea, haven't done excessive research, cannot tell. I just thought that it would be a cool way to have something to showcase my coding abilities (or lack of them). Live long and prosper to all the people who are reading this. 

## Technologies
 - C++ 20
 - conan and cmake for building and package management
 - googletest for unit testing
 - boost/graph for graph representation and algorithms
 - copilot for vibes
 - matplotlib for the charts
 - clang-format for code formatting

Common, I write this mostly to show that I can write some :>

## Build (linux supremacy)
In the root directory of the project, run:
```
conan install . --build=missing
conan build .
```

The programs end up in `build/Release/`. Run them from the project root, so results land in `results/`.

## Programs
 - `DuckyDuck_unit_tests` - the tests.
 - `DuckyDuck_compare_structures` - how long different starting graphs stay connected under the c/d² model. Sweeps starting structures, values of c and edge removal probabilities, and writes every run to `results/compare_structures<time>/results.json`. Try `--help`, for example:
   ```
   ./build/Release/DuckyDuck_compare_structures --strengths 0.02 0.05 --runs 200
   ```
 - `DuckyDuck_record_simulation` - runs one simulation and records every iteration, for the viewer below:
   ```
   ./build/Release/DuckyDuck_record_simulation --structure cliques --groups 6 --nodes 36 --edges 95 --strength 0.04 --p-remove 0.04 --keep-going
   ```
 - `DuckyDuck_study_simple_graphs`, `DuckyDuck_iteration_simple_graph` - older experiments with the uniform model.
 - `scripts/plot_results.py` - turns a `results.json` into the charts below (needs `pip install matplotlib`):
   ```
   python3 scripts/plot_results.py results/compare_structures<time>/results.json
   ```

Starting structures (all connected, with exactly the number of edges you ask for): `random`, `star`, `preferential` (a few big hubs), `communities` (groups with most edges inside them) and `cliques` (groups that are as close to cliques as the edge count allows).

## Watching a simulation
Open `viewer/index.html` in a browser and load a recording made by `DuckyDuck_record_simulation` (or drop the file on the page). You can play it, step through it, drag nodes around, and color the nodes by group or by connected component. Edges added in the current iteration are green, removed ones are dashed red, and nodes that lost all their edges get a red ring. The page loads d3 from a CDN, so it needs an internet connection.

## First results
The model from above: every edge disappears with probability `p_remove = 0.05` per iteration, and a missing edge between two nodes at distance d appears with probability c/d². Every starting graph has 40 nodes and 80 edges, so only the *structure* differs. Each point is 400 runs of up to 1000 iterations.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/structures/connected-after-dark.svg">
  <img alt="Share of runs still connected after 100 iterations against c, one line per starting structure. All are 0% up to c = 0.04 and then rise; the star is highest and preferential attachment lowest." src="docs/structures/connected-after-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/structures/survival-dark.svg">
  <img alt="Share of runs still connected over time for c = 0.04, 0.08 and 0.12. At 0.04 every structure is gone by about 50 iterations; at 0.08 and 0.12 the curves flatten out, with the star on top and preferential attachment at the bottom." src="docs/structures/survival-light.svg">
</picture>

Share of runs still connected after 100 iterations (the numbers behind the first chart, all of them in [`docs/structures/summary.md`](docs/structures/summary.md)):

| Starting structure | c = 0.04 | c = 0.06 | c = 0.08 | c = 0.1 | c = 0.12 | c = 0.2 |
|---|---|---|---|---|---|---|
| Random | 0% | 10% | 43% | 65% | 75% | 88% |
| Star | 0% | 18% | 54% | 76% | 84% | 95% |
| Preferential attachment | 0% | 4% | 22% | 38% | 41% | 75% |
| Communities | 0% | 8% | 44% | 66% | 76% | 90% |
| Cliques | 0% | 8% | 33% | 62% | 68% | 86% |

What I read from it (for this model and these parameters, nothing more):
 - **There is a tipping point.** Below c ≈ 0.05 every network falls apart within a few dozen iterations, whatever it started as. Above c ≈ 0.1 most of them never do (preferential attachment needs about c = 0.15): a network that survives the first few iterations fills in through friends of friends and stays connected for good. The curves flatten out instead of slowly decaying.
 - **The structure matters near the tipping point, and in the first few iterations.** That is when a network either fills in or loses a node.
 - **The star survives best.** Every pair of nodes is at distance 2 from the start, so every missing edge appears with the highest possible probability, c/4, and the network fills in fastest.
 - **Preferential attachment survives worst.** Many nodes hang on a single edge, and losing it isolates them before new edges can form. Around 30% of these networks split in the very first iteration.
 - **Cliques do slightly worse than random graphs.** The groups are held together by only a few bridges.

So in this model the "dictatorship" is the most robust network. But edges here disappear at random. In real life the hub is the obvious target: see Albert et al. below, where hub-centred networks survive random failures and collapse under attack. Removing the hub on purpose is the next experiment.

Reproduce with:
```
./build/Release/DuckyDuck_compare_structures --nodes 40 --edges 80 --p-removes 0.05 --strengths 0.01 0.02 0.03 0.04 0.06 0.08 0.1 0.12 0.15 0.2 --runs 400 --max-iterations 1000
python3 scripts/plot_results.py results/compare_structures<time>/results.json --survival-strengths 0.04 0.08 0.12
```

## Related work
The idea isn't new, which is good news: there is plenty to compare with.
 - **Dynamical percolation** (Häggström, Peres and Steif, 1997): every edge switches on and off independently over time. That's `SimpleGraph`.
 - **Marsili, Vega-Redondo and Slanina, "The rise and fall of a networked society: A formal model" (PNAS, 2004)**: links decay at a constant rate and new ones form mostly between friends of friends. Very close to the c/d² model, and they also find that a network can suddenly flip between a well-connected and a fragmented state.
 - **Jin, Girvan and Newman, "Structure of growing social networks" (2001)** and **Davidsen, Ebel and Bornholdt, "Emergence of a small world from local interactions" (2002)**: social networks that grow by friends introducing friends.
 - **Albert, Jeong and Barabási, "Error and attack tolerance of complex networks" (Nature, 2000)**: networks with hubs survive random failures well but break apart when the hubs are attacked.
 - **Kleinberg, "Navigation in a small world" (Nature, 2000)**: long-range links with probability proportional to 1/dʳ. On a 2D grid, r = 2 is the special value, so Newton's square shows up there too (with grid distance instead of graph distance).
