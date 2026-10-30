#!/usr/bin/env python3
"""Plots the results.json written by DuckyDuck_compare_structures.

Writes to --output-dir (default: next to results.json):
  survival-{light,dark}.svg         share of runs still connected after every
                                    iteration, one panel per value of c
  connected-after-{light,dark}.svg  share of runs still connected after
                                    --after iterations, against c
  summary.md                        the numbers behind both charts, as tables

Needs matplotlib:  pip install matplotlib
Example:           python3 scripts/plot_results.py results/<run>/results.json
"""

import argparse
import bisect
import json
import pathlib

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.ticker import (FixedLocator, FuncFormatter,  # noqa: E402
                               MultipleLocator, NullLocator,
                               PercentFormatter)

# Fixed order, so a structure keeps its color in every chart.
STRUCTURES = [
    ("random", "Random"),
    ("star", "Star"),
    ("preferential", "Preferential attachment"),
    ("communities", "Communities"),
    ("cliques", "Cliques"),
]

# Categorical slots 1-5 of a palette checked for color-vision deficiencies,
# stepped separately for light and dark backgrounds.
THEMES = {
    "light": {
        "surface": "#fcfcfb", "ink": "#0b0b0b", "secondary": "#52514e",
        "muted": "#898781", "grid": "#e1e0d9", "axis": "#c3c2b7",
        "series": ["#2a78d6", "#eb6834", "#1baf7a", "#eda100", "#e87ba4"],
    },
    "dark": {
        "surface": "#1a1a19", "ink": "#f0efec", "secondary": "#c3c2b7",
        "muted": "#898781", "grid": "#2c2c2a", "axis": "#383835",
        "series": ["#3987e5", "#d95926", "#199e70", "#c98500", "#d55181"],
    },
}

# Sizes in points (1 px = 0.75 pt): 2 px lines, 8 px markers with a 2 px ring.
LINE = 1.5
MARKER = 6
RING = 1.5
HAIRLINE = 0.75


def share_connected_after(result, runs, cap, t):
    """Share of runs still connected after t iterations."""
    if t >= cap:
        return result["num_still_connected"] / runs
    iterations = result["iterations"]  # sorted by the C++ program
    return (len(iterations) - bisect.bisect_right(iterations, t)) / runs


def style_axes(ax, theme):
    ax.set_facecolor(theme["surface"])
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(theme["axis"])
        ax.spines[side].set_linewidth(HAIRLINE)
    ax.tick_params(colors=theme["muted"], labelcolor=theme["secondary"],
                   width=HAIRLINE, labelsize=9)
    ax.grid(axis="y", color=theme["grid"], linewidth=HAIRLINE)
    ax.set_axisbelow(True)
    ax.yaxis.set_major_formatter(PercentFormatter(1.0, decimals=0))
    ax.set_ylim(0, 1.02)


def add_titles(fig, theme, title, subtitle):
    fig.text(0.012, 0.975, title, color=theme["ink"], fontsize=13,
             fontweight="bold", va="top")
    fig.text(0.012, 0.915, subtitle, color=theme["secondary"], fontsize=9.5,
             va="top")


def add_legend(fig, handles, theme):
    legend = fig.legend(handles=handles, loc="upper left", ncol=len(handles),
                        bbox_to_anchor=(0.005, 0.86), frameon=False,
                        fontsize=9, handlelength=2.2, columnspacing=1.4)
    for text in legend.get_texts():
        text.set_color(theme["ink"])


def plot_survival(data, structures, strengths, theme, path):
    runs, cap = data["runs"], data["settings"]["max_iterations"]
    fig, axes = plt.subplots(1, len(strengths), sharey=True,
                             figsize=(3.3 * len(strengths), 3.9))
    if len(strengths) == 1:
        axes = [axes]
    fig.patch.set_facecolor(theme["surface"])
    times = list(range(1, cap + 1))
    handles = []
    for ax, strength in zip(axes, strengths):
        style_axes(ax, theme)
        for slot, (name, label) in enumerate(structures):
            result = data["by_key"].get((name, strength))
            if result is None:
                continue
            shares = [share_connected_after(result, runs, cap, t) for t in times]
            (line,) = ax.step(times, shares, where="post", label=label,
                              color=theme["series"][slot], linewidth=LINE,
                              solid_joinstyle="round", solid_capstyle="round")
            if ax is axes[0]:
                handles.append(line)
        ax.set_xscale("log")
        ax.set_xlim(1, cap)
        ax.xaxis.set_major_locator(FixedLocator(
            [t for t in (1, 10, 100, 1000, 10000) if t <= cap]))
        ax.xaxis.set_minor_locator(NullLocator())
        ax.xaxis.set_major_formatter(FuncFormatter(lambda t, _: f"{t:g}"))
        ax.set_title(f"c = {strength:g}", color=theme["ink"], fontsize=10,
                     loc="left")
        ax.set_xlabel("Iterations", color=theme["secondary"], fontsize=9)
    axes[0].set_ylabel("Still connected", color=theme["secondary"], fontsize=9)
    add_titles(fig, theme, "How long each starting structure stays connected",
               data["subtitle"])
    add_legend(fig, handles, theme)
    fig.subplots_adjust(left=0.07, right=0.97, top=0.7, bottom=0.15,
                        wspace=0.16)
    fig.savefig(path, facecolor=theme["surface"], metadata={"Date": None})
    plt.close(fig)


def plot_connected_after(data, structures, strengths, after, theme, path):
    runs, cap = data["runs"], data["settings"]["max_iterations"]
    fig, ax = plt.subplots(figsize=(7.5, 4.3))
    fig.patch.set_facecolor(theme["surface"])
    style_axes(ax, theme)
    handles = []
    for slot, (name, label) in enumerate(structures):
        points = [(c, share_connected_after(data["by_key"][(name, c)], runs,
                                            cap, after))
                  for c in strengths if (name, c) in data["by_key"]]
        (line,) = ax.plot(*zip(*points), label=label,
                          color=theme["series"][slot], linewidth=LINE,
                          marker="o", markersize=MARKER,
                          markeredgecolor=theme["surface"],
                          markeredgewidth=RING, solid_joinstyle="round",
                          solid_capstyle="round")
        handles.append(line)
    ax.set_xlabel("Connection strength c (a missing edge appears with "
                  "probability c / d²)", color=theme["secondary"], fontsize=9)
    ax.set_ylabel(f"Still connected after {after} iterations",
                  color=theme["secondary"], fontsize=9)
    ax.set_xlim(0, max(strengths) * 1.04)
    ax.xaxis.set_major_locator(MultipleLocator(0.05 if max(strengths) > 0.1
                                               else 0.02))
    ax.xaxis.set_major_formatter(FuncFormatter(lambda c, _: f"{c:g}"))
    add_titles(fig, theme, "Where the starting structure matters",
               data["subtitle"])
    add_legend(fig, handles, theme)
    fig.subplots_adjust(left=0.1, right=0.97, top=0.75, bottom=0.13)
    fig.savefig(path, facecolor=theme["surface"], metadata={"Date": None})
    plt.close(fig)


def write_summary(data, structures, strengths, after, path):
    runs, cap = data["runs"], data["settings"]["max_iterations"]
    header = "| Starting structure | " + " | ".join(
        f"c = {c:g}" for c in strengths) + " |"
    rule = "|---|" + "---|" * len(strengths)

    def row(label, cells):
        return f"| {label} | " + " | ".join(cells) + " |"

    lines = [f"{data['subtitle']}.", "",
             f"Share of runs still connected after {after} iterations:", "",
             header, rule]
    for name, label in structures:
        lines.append(row(label, [
            f"{share_connected_after(data['by_key'][(name, c)], runs, cap, after):.0%}"
            for c in strengths]))
    lines += ["", f"Median iterations until the graph splits ({cap}+ means "
              "more than half the runs never split):", "", header, rule]
    for name, label in structures:
        cells = []
        for c in strengths:
            result = data["by_key"][(name, c)]
            capped = result["num_still_connected"] > runs // 2
            cells.append(f"{cap}+" if capped else str(result["median"]))
        lines.append(row(label, cells))
    path.write_text("\n".join(lines) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("results", type=pathlib.Path,
                        help="results.json from DuckyDuck_compare_structures")
    parser.add_argument("--output-dir", type=pathlib.Path,
                        help="where to write the charts (default: next to "
                        "results.json)")
    parser.add_argument("--after", type=int, default=100,
                        help="iterations for the connected-after chart "
                        "(default 100)")
    parser.add_argument("--survival-strengths", type=float, nargs="+",
                        help="values of c to show as survival panels "
                        "(default: smallest, middle and largest)")
    parser.add_argument("--p-remove", type=float,
                        help="which p_remove to plot if the run has several")
    args = parser.parse_args()

    data = json.loads(args.results.read_text())
    p_removes = sorted({r["p_remove"] for r in data["results"]})
    p_remove = args.p_remove if args.p_remove is not None else p_removes[0]
    if len(p_removes) > 1 and args.p_remove is None:
        print(f"Several values of p_remove; plotting {p_remove}. "
              "Choose another with --p-remove.")
    results = [r for r in data["results"] if r["p_remove"] == p_remove]
    if not results:
        parser.error(f"no results with p_remove = {p_remove}")
    data["by_key"] = {(r["structure"], r["strength"]): r for r in results}
    strengths = sorted({r["strength"] for r in results})
    structures = [s for s in STRUCTURES
                  if any(r["structure"] == s[0] for r in results)]
    settings = data["settings"]
    data["subtitle"] = (
        f"{settings['num_nodes']} nodes, {settings['num_edges']} edges, "
        f"p_remove = {p_remove:g}, {data['runs']} runs per point")

    survival_strengths = args.survival_strengths or sorted(
        {strengths[0], strengths[len(strengths) // 2], strengths[-1]})
    unknown = [c for c in survival_strengths if c not in strengths]
    if unknown:
        parser.error(f"no results for c = {unknown}; available: {strengths}")

    output_dir = args.output_dir or args.results.parent
    output_dir.mkdir(parents=True, exist_ok=True)
    plt.rcParams.update({"font.family": "DejaVu Sans", "svg.fonttype": "path",
                         "svg.hashsalt": "duckyduck"})
    for name, theme in THEMES.items():
        plot_survival(data, structures, survival_strengths, theme,
                      output_dir / f"survival-{name}.svg")
        plot_connected_after(data, structures, strengths, args.after, theme,
                             output_dir / f"connected-after-{name}.svg")
    write_summary(data, structures, strengths, args.after,
                  output_dir / "summary.md")
    print(f"Wrote charts and summary.md to {output_dir}")


if __name__ == "__main__":
    main()
