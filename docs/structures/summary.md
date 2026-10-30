40 nodes, 80 edges, p_remove = 0.05, 400 runs per point.

Share of runs still connected after 100 iterations:

| Starting structure | c = 0.01 | c = 0.02 | c = 0.03 | c = 0.04 | c = 0.06 | c = 0.08 | c = 0.1 | c = 0.12 | c = 0.15 | c = 0.2 |
|---|---|---|---|---|---|---|---|---|---|---|
| Random | 0% | 0% | 0% | 0% | 10% | 43% | 65% | 75% | 83% | 88% |
| Star | 0% | 0% | 0% | 0% | 18% | 54% | 76% | 84% | 90% | 95% |
| Preferential attachment | 0% | 0% | 0% | 0% | 4% | 22% | 38% | 41% | 58% | 75% |
| Communities | 0% | 0% | 0% | 0% | 8% | 44% | 66% | 76% | 81% | 90% |
| Cliques | 0% | 0% | 0% | 0% | 8% | 33% | 62% | 68% | 77% | 86% |

Median iterations until the graph splits (1000+ means more than half the runs never split):

| Starting structure | c = 0.01 | c = 0.02 | c = 0.03 | c = 0.04 | c = 0.06 | c = 0.08 | c = 0.1 | c = 0.12 | c = 0.15 | c = 0.2 |
|---|---|---|---|---|---|---|---|---|---|---|
| Random | 5 | 5 | 6 | 6 | 9 | 16 | 1000+ | 1000+ | 1000+ | 1000+ |
| Star | 3 | 4 | 5 | 6 | 10 | 633 | 1000+ | 1000+ | 1000+ | 1000+ |
| Preferential attachment | 2 | 2 | 2 | 2 | 2 | 3 | 4 | 4 | 1000+ | 1000+ |
| Communities | 5 | 6 | 6 | 7 | 8 | 18 | 1000+ | 1000+ | 1000+ | 1000+ |
| Cliques | 4 | 4 | 5 | 6 | 8 | 11 | 1000+ | 1000+ | 1000+ | 1000+ |
