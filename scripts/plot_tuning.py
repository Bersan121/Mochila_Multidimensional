#!/usr/bin/env python3
"""Figuras da calibração: gap LP médio ± desvio-padrão entre sementes por valor de cada parâmetro.

Lê tuning/decisions.json (gerado por scripts/tune.py) e grava report/fig/tuning_<param>.png.
"""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SERIES = "#257de0"       # slot categórico 1 (paleta de referência)
TEXT = "#191919"
TEXT_2 = "#666666"
GRID = "#e5e5e5"

LABELS = {
    "beta": ("β (viés de eficiência)", lambda v: f"{v['beta']:g}"),
    "P": ("P (tamanho da população)", lambda v: f"{v['P']:g}"),
    "pe_pm": ("(pe, pm)", lambda v: f"pe={v['pe']:.2f}\npm={v['pm']:.2f}"),
    "rhoe": ("ρe (prob. de herdar da elite)", lambda v: f"{v['rhoe']:g}"),
    "pls": ("p_ls (prob. de busca local)", lambda v: f"{v['pls']:g}"),
    "restart": ("R (gerações sem melhora até reiniciar)", lambda v: "∞" if v["restart"] == 0 else f"{v['restart']:g}"),
}


def plot_step(step, out):
    title, fmt = LABELS[step["passo"]]
    vals = step["valores"]
    xs = list(range(len(vals)))
    means = [v["gap_medio"] for v in vals]
    sds = [v["dp_sementes"] for v in vals]
    chosen = [v["valor"] == step["escolhido"] for v in vals]

    fig, ax = plt.subplots(figsize=(6.4 if len(vals) > 4 else 4.8, 3.4), dpi=200)
    ax.errorbar(xs, means, yerr=sds, fmt="none", ecolor=SERIES, elinewidth=1.5, capsize=4, zorder=2)
    for x, m, sd, c in zip(xs, means, sds, chosen):
        ax.plot(x, m, marker="o", markersize=8, zorder=3, color=SERIES,
                markerfacecolor=SERIES if c else "white", markeredgewidth=2)
        # Rótulo acima da barra de erro, centrado: não invade os vizinhos.
        ax.annotate(f"{m:.3f}" + ("\nescolhido" if c else ""), (x, m + sd), xytext=(0, 4),
                    textcoords="offset points", ha="center", va="bottom", fontsize=8,
                    color=TEXT if c else TEXT_2, fontweight="bold" if c else "normal")
    lo = min(m - sd for m, sd in zip(means, sds))
    hi = max(m + sd for m, sd in zip(means, sds))
    ax.set_ylim(lo - 0.05 * (hi - lo), hi + 0.25 * (hi - lo))
    ax.set_xticks(xs, [fmt(v["valor"]) for v in vals], fontsize=8, color=TEXT)
    ax.set_xlim(-0.5, len(vals) - 0.5)
    ax.set_xlabel(title, fontsize=9, color=TEXT)
    ax.set_ylabel("gap LP médio (%)", fontsize=9, color=TEXT)
    ax.tick_params(axis="y", labelsize=8, colors=TEXT_2)
    ax.grid(axis="y", color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)
    for s in ("top", "right"):
        ax.spines[s].set_visible(False)
    for s in ("left", "bottom"):
        ax.spines[s].set_color(GRID)
    fig.text(0.01, 0.01, "27 instâncias × 2 sementes por valor; barras: desvio-padrão entre sementes",
             fontsize=6.5, color=TEXT_2)
    fig.tight_layout(rect=(0, 0.04, 1, 1))
    fig.savefig(out)
    plt.close(fig)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--decisions", type=Path, default=ROOT / "tuning" / "decisions.json")
    ap.add_argument("--outdir", type=Path, default=ROOT / "report" / "fig")
    args = ap.parse_args()
    data = json.loads(args.decisions.read_text())
    args.outdir.mkdir(parents=True, exist_ok=True)
    for step in data["passos"]:
        out = args.outdir / f"tuning_{step['passo']}.png"
        plot_step(step, out)
        print(out)


if __name__ == "__main__":
    main()
