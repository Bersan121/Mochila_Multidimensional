#!/usr/bin/env python3
"""Análise dos experimentos (Seções 7 e 8 do relatório).

Lê results/{validation,ablation,convergence,final}.csv, results/conv/*.csv e data/reference.csv.
Gera tabelas em report/tab/ (CSV, Markdown e LaTeX) e figuras em report/fig/ (PNG 300 dpi e PDF).
Experimentos ausentes são pulados com aviso. Uso: .venv/bin/python scripts/analyze.py
"""
import json
import math
import os
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.ticker import FuncFormatter, LogLocator, NullFormatter  # noqa: E402
import numpy as np  # noqa: E402
import pandas as pd  # noqa: E402
import scikit_posthocs as sp  # noqa: E402
from scipy import stats  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
RES = Path(os.environ.get("MKP_RESULTS", ROOT / "results"))  # MKP_*: só para testar o script
TAB = Path(os.environ.get("MKP_TAB", ROOT / "report" / "tab"))
FIG = Path(os.environ.get("MKP_FIG", ROOT / "report" / "fig"))
CALIB_IDX = {9, 19, 29}
VARIANTS = ["greedy", "greedy_ls", "rk_pure", "rk_bias", "rk_seed", "rk_ls", "full"]
CHAIN = [("rk_pure", "rk_bias"), ("rk_bias", "rk_seed"), ("rk_seed", "rk_ls"), ("rk_ls", "full")]

# Paleta de referência (skill de visualização): slots categóricos em ordem fixa, textos e grade recessivos.
C = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17", "#6a4ce2"]
TEXT, TEXT_2, GRID = "#191919", "#666666", "#e5e5e5"
plt.rcParams.update({
    "font.size": 9, "axes.edgecolor": GRID, "axes.labelcolor": TEXT, "xtick.color": TEXT_2, "ytick.color": TEXT_2,
    "axes.grid": True, "grid.color": GRID, "grid.linewidth": 0.8, "axes.axisbelow": True,
    "axes.spines.top": False, "axes.spines.right": False, "legend.frameon": False, "lines.linewidth": 2,
})

STATS = {}  # números-chave do relatório (tab/estatisticas.json e tab/numeros.tex)


# ---------------------------------------------------------------- utilidades
def num(x, d=3):
    """Número com vírgula decimal (texto em português)."""
    if x is None or (isinstance(x, float) and math.isnan(x)):
        return "—"
    if isinstance(x, (int, np.integer)):
        return str(int(x))
    return f"{x:.{d}f}".replace(".", ",")


def pval(p):
    if p is None or (isinstance(p, float) and math.isnan(p)):
        return "—"
    return "< 0,001" if p < 0.001 else num(p, 3)


def save_table(df, name, formats=None, latex_cols=None, spec=None, env="tabular"):
    """Grava name.csv (números crus), name.md e name.tex (corpo de tabular com booktabs, com as réguas)."""
    TAB.mkdir(parents=True, exist_ok=True)
    df.to_csv(TAB / f"{name}.csv", index=False)
    formats = formats or {}

    def cell(col, v):
        f = formats.get(col)
        if callable(f):
            return f(v)
        if isinstance(v, (float, np.floating)):
            return num(float(v), f if isinstance(f, int) else 3)
        return str(v)

    rows = [[cell(c, v) for c, v in zip(df.columns, r)] for r in df.itertuples(index=False)]
    md = ["| " + " | ".join(df.columns) + " |", "|" + "---|" * len(df.columns)]
    md += ["| " + " | ".join(r) + " |" for r in rows]
    (TAB / f"{name}.md").write_text("\n".join(md) + "\n")

    def tex_escape(s):
        return (str(s).replace("\\", "\\textbackslash{}").replace("_", "\\_").replace("%", "\\%")
                .replace("&", "\\&").replace("#", "\\#").replace("±", "$\\pm$").replace("×", "$\\times$")
                .replace("α", "$\\alpha$").replace("≥", "$\\geq$").replace("—", "--")
                .replace("β", "$\\beta$").replace("ρe", "$\\rho_e$").replace("ρ", "$\\rho$")
                .replace("∞", "$\\infty$").replace("→", "$\\to$").replace("µ", "\\textmu{}"))

    head = latex_cols or list(df.columns)
    spec = spec or ("l" + "r" * (len(df.columns) - 1))
    lines = [f"\\begin{{{env}}}{{{spec}}}", "\\toprule", " & ".join(tex_escape(h) if not h.startswith(("$", "\\")) else h for h in head) + " \\\\",
             "\\midrule"] + (["\\endhead"] if env == "longtable" else [])
    for r, raw in zip(rows, df.itertuples(index=False)):
        bold = any(isinstance(v, str) and v.startswith(("Total", "Subtotal", "Geral")) for v in raw)
        cells = [tex_escape(v) for v in r]
        if bold:
            cells = [f"\\textbf{{{c}}}" if c not in ("", "--") else c for c in cells]
            lines.append("\\midrule")
        lines.append(" & ".join(cells) + " \\\\")
    lines += ["\\bottomrule", f"\\end{{{env}}}"]
    (TAB / f"{name}.tex").write_text("\n".join(lines) + "\n")


def save_fig(fig, name):
    FIG.mkdir(parents=True, exist_ok=True)
    fig.savefig(FIG / f"{name}.png", dpi=300, bbox_inches="tight")
    fig.savefig(FIG / f"{name}.pdf", bbox_inches="tight")
    plt.close(fig)


def load(exp):
    path = RES / f"{exp}.csv"
    if not path.exists():
        print(f"aviso: {path} não existe; seção pulada")
        return None
    return pd.read_csv(path)


def holm(pvals):
    """Correção de Holm-Bonferroni."""
    m = len(pvals)
    order = np.argsort(pvals)
    adj = np.empty(m)
    running = 0.0
    for rank, i in enumerate(order):
        running = max(running, (m - rank) * pvals[i])
        adj[i] = min(1.0, running)
    return adj


def rank_biserial(a, b):
    """Correlação rank-biserial pareada (tamanho de efeito do Wilcoxon): >0 quando a > b."""
    d = np.asarray(a) - np.asarray(b)
    d = d[d != 0]
    if len(d) == 0:
        return 0.0
    r = stats.rankdata(np.abs(d))
    return float((r[d > 0].sum() - r[d < 0].sum()) / r.sum())


REF = pd.read_csv(ROOT / "data" / "reference.csv")
REF["gap_cb"] = 100 * (REF.lp - REF.bks_cb) / REF.lp


def with_ref(df):
    d = df.merge(REF[["instancia", "bks_cb", "lp", "gap_cb"]], on="instancia", how="left")
    d["gap_lp"] = 100 * (d.lp - d.best) / d.lp
    d["gap_bks"] = 100 * (d.bks_cb - d.best) / d.bks_cb
    return d


# ---------------------------------------------------------------- 1. validação
def validation():
    df = load("validation")
    if df is None:
        return
    opt = {0: 3800, 1: 8706.1, 2: 4015, 3: 6120, 4: 12400, 5: 10618, 6: 16537}
    df["opt"] = df.idx.map(opt)
    df["hit"] = (df.best - df.opt).abs() < 1e-6
    t = df.groupby(["instancia", "n", "m"], sort=False).agg(
        otimo=("opt", "first"), melhor=("best", "max"), media=("best", "mean"), pior=("best", "min"),
        acerto=("hit", "mean"), aval_ate_melhor=("evals_to_best", "mean"), tempo=("total_time", "mean")).reset_index()
    t["acerto"] *= 100
    t.columns = ["Instância", "n", "m", "Ótimo", "Melhor", "Média", "Pior", "Acerto (%)", "Aval. até o melhor",
                 "Tempo (s)"]
    save_table(t, "validacao", {"Ótimo": lambda v: f"{v:g}".replace(".", ","),
                                "Melhor": lambda v: f"{v:g}".replace(".", ","), "Média": 1, "Pior": lambda v: f"{v:g}".replace(".", ","),
                                "Acerto (%)": 0, "Aval. até o melhor": 0, "Tempo (s)": 2})
    STATS["validacao"] = {"execucoes": int(len(df)), "acertos": int(df.hit.sum()),
                          "aval_ate_melhor_max": int(df.evals_to_best.max())}


# ---------------------------------------------------------------- 2-3, 6-7. teste final
def per_instance_final(df):
    d = with_ref(df)
    g = d.groupby("instancia")
    pi = pd.DataFrame({
        "m": g.m.first(), "n": g.n.first(), "alpha": g.alpha.first(), "idx": g.idx.first(),
        "bks_cb": g.bks_cb.first(), "lp": g.lp.first(), "gap_cb": g.gap_cb.first(),
        "melhor": g.best.max(), "media": g.best.mean(), "dp": g.best.std(ddof=1), "pior": g.best.min(),
        "gap_media": g.gap_lp.mean(), "gap_dp": g.gap_lp.std(ddof=1),
        "acerto": g.apply(lambda x: (x.best >= x.bks_cb).mean() * 100, include_groups=False),
        "tempo": g.total_time.mean(), "tempo_ate_melhor": g.time_to_best.mean(),
        "aval_ate_melhor": g.evals_to_best.mean(), "execucoes": g.size(),
    }).reset_index()
    pi["gap_melhor"] = 100 * (pi.lp - pi.melhor) / pi.lp
    pi["status"] = np.where(pi.melhor > pi.bks_cb, "superou", np.where(pi.melhor == pi.bks_cb, "igualou", "perdeu"))
    return pi.sort_values(["m", "n", "idx"]).reset_index(drop=True)


def summarize(g):
    return pd.Series({
        "gap_melhor": g.gap_melhor.mean(), "gap_media": g.gap_media.mean(), "gap_dp": g.gap_dp.mean(),
        "gap_cb": g.gap_cb.mean(), "superou": int((g.status == "superou").sum()),
        "igualou": int((g.status == "igualou").sum()), "perdeu": int((g.status == "perdeu").sum()),
        "acerto": g.acerto.mean(), "tempo": g.tempo.mean(), "instancias": len(g),
    })


def final():
    df = load("final")
    if df is None:
        return None
    pi = per_instance_final(df)

    rows = []
    for (m, n), gmn in pi.groupby(["m", "n"]):
        for a, ga in gmn.groupby("alpha"):
            rows.append({"m×n": f"{m}×{n}", "α": num(a, 2), **summarize(ga)})
        rows.append({"m×n": f"Subtotal {m}×{n}", "α": "todas", **summarize(gmn)})
    rows.append({"m×n": "Total geral", "α": "todas", **summarize(pi)})
    rows.append({"m×n": "Total sem calibração", "α": "todas", **summarize(pi[~pi.idx.isin(CALIB_IDX)])})
    t = pd.DataFrame(rows)
    t["media ± dp"] = [f"{num(a)} ± {num(b)}" for a, b in zip(t.gap_media, t.gap_dp)]
    out = t[["m×n", "α", "gap_melhor", "media ± dp", "gap_cb", "superou", "igualou", "perdeu", "acerto", "tempo"]]
    out.columns = ["m×n", "α", "Gap LP melhor (%)", "Gap LP média ± dp (%)", "Gap LP CB (%)", "Sup.", "Igual.",
                   "Perd.", "Acerto (%)", "Tempo (s)"]
    INT = lambda v: str(int(round(v)))
    cnt = {"Sup.": INT, "Igual.": INT, "Perd.": INT}
    save_table(out, "tabela_mae", {"Gap LP melhor (%)": 3, "Gap LP CB (%)": 3, "Acerto (%)": 1, "Tempo (s)": 2, **cnt},
               spec="llrrrrrrrr")
    t.to_csv(TAB / "tabela_mae_numerica.csv", index=False)

    # Resumo por m×n (slides).
    rs = []
    for (m, n), gmn in pi.groupby(["m", "n"]):
        rs.append({"m×n": f"{m}×{n}", **summarize(gmn)})
    rs.append({"m×n": "Geral", **summarize(pi)})
    r = pd.DataFrame(rs)[["m×n", "gap_melhor", "gap_media", "gap_cb", "superou", "igualou", "perdeu", "tempo"]]
    r.columns = ["m×n", "Melhor de 10 (%)", "Média (%)", "CB (%)", "Sup.", "Igual.", "Perd.", "Tempo (s)"]
    save_table(r, "resumo_mxn", {"Tempo (s)": 2, **cnt})

    # Apêndice por instância.
    ap = pi[["instancia", "bks_cb", "lp", "melhor", "media", "dp", "pior", "gap_melhor", "gap_media", "gap_cb",
             "acerto"]].copy()
    ap.columns = ["Instância", "BKS CB", "LP", "Melhor", "Média", "DP", "Pior", "Gap melhor", "Gap média", "Gap CB",
                  "Acerto (%)"]
    save_table(ap, "por_instancia", {"BKS CB": lambda v: f"{v:.0f}", "LP": 1, "Melhor": lambda v: f"{v:.0f}",
                                     "Média": 1, "DP": 1, "Pior": lambda v: f"{v:.0f}", "Gap melhor": 3,
                                     "Gap média": 3, "Gap CB": 3, "Acerto (%)": 0}, env="longtable")

    # 3. Wilcoxon: melhor de 10 vs CB (gap LP), 270 instâncias.
    w = stats.wilcoxon(pi.gap_melhor, pi.gap_cb)
    diff = pi.gap_melhor - pi.gap_cb
    wm = stats.wilcoxon(pi.gap_media, pi.gap_cb)
    STATS["final"] = {
        "instancias": int(len(pi)), "execucoes": int(len(df)), "inviaveis": int((df.feasible != 1).sum()),
        "gap_melhor": float(pi.gap_melhor.mean()), "gap_media": float(pi.gap_media.mean()),
        "gap_dp": float(pi.gap_dp.mean()), "gap_cb": float(pi.gap_cb.mean()),
        "gap_melhor_sem_calib": float(pi[~pi.idx.isin(CALIB_IDX)].gap_melhor.mean()),
        "gap_cb_sem_calib": float(pi[~pi.idx.isin(CALIB_IDX)].gap_cb.mean()),
        "superou": int((pi.status == "superou").sum()), "igualou": int((pi.status == "igualou").sum()),
        "perdeu": int((pi.status == "perdeu").sum()), "acerto_medio": float(pi.acerto.mean()),
        "tempo_medio": float(pi.tempo.mean()), "tempo_total_h": float(df.total_time.sum() / 3600),
        "wilcoxon_melhor_vs_cb": {"p": float(w.pvalue), "estatistica": float(w.statistic),
                                  "mediana_dif": float(diff.median()), "media_dif": float(diff.mean()),
                                  "rank_biserial": rank_biserial(pi.gap_melhor, pi.gap_cb),
                                  "inst_melhor_gap_menor": int((diff < 0).sum()),
                                  "inst_iguais": int((diff == 0).sum()), "inst_pior": int((diff > 0).sum())},
        "wilcoxon_media_vs_cb": {"p": float(wm.pvalue), "mediana_dif": float((pi.gap_media - pi.gap_cb).median())},
        "aval_ate_melhor_media": float(pi.aval_ate_melhor.mean()),
        "frac_aval_ate_melhor_ultimo_quarto": float((df.evals_to_best > 0.75 * df.total_evals).mean()),
        "gap_dp_max": {"instancia": pi.loc[pi.gap_dp.idxmax(), "instancia"], "dp": float(pi.gap_dp.max())},
    }
    for a in (0.25, 0.5, 0.75):
        s = pi[pi.alpha == a]
        STATS["final"][f"alpha_{a}"] = {"gap_melhor": float(s.gap_melhor.mean()), "gap_cb": float(s.gap_cb.mean()),
                                        "superou": int((s.status == "superou").sum()),
                                        "perdeu": int((s.status == "perdeu").sum())}
    for m in (5, 10, 30):
        s = pi[pi.m == m]
        STATS["final"][f"m_{m}"] = {"gap_melhor": float(s.gap_melhor.mean()), "gap_cb": float(s.gap_cb.mean()),
                                    "superou": int((s.status == "superou").sum()),
                                    "perdeu": int((s.status == "perdeu").sum())}
    est = pd.DataFrame([
        {"Teste": "Wilcoxon pareado: gap do melhor de 10 vs. gap CB (270)", "Estatística": w.statistic,
         "p-valor": pval(w.pvalue), "Mediana da diferença (p.p.)": diff.median(),
         "Melhor / igual / pior que CB": f"{(diff < 0).sum()} / {(diff == 0).sum()} / {(diff > 0).sum()}"},
        {"Teste": "Wilcoxon pareado: gap médio (10 sementes) vs. gap CB (270)", "Estatística": wm.statistic,
         "p-valor": pval(wm.pvalue), "Mediana da diferença (p.p.)": (pi.gap_media - pi.gap_cb).median(),
         "Melhor / igual / pior que CB": " / ".join(str(int(v)) for v in (
             ((pi.gap_media - pi.gap_cb) < 0).sum(), ((pi.gap_media - pi.gap_cb) == 0).sum(),
             ((pi.gap_media - pi.gap_cb) > 0).sum()))},
    ])
    save_table(est, "wilcoxon_vs_cb", {"Estatística": 1, "Mediana da diferença (p.p.)": 4},
               spec=">{\\raggedright\\arraybackslash}p{55mm}rrrr")

    fig_gap_vs_n(pi)
    fig_time(pi)
    return pi


def fig_gap_vs_n(pi):
    g = pi.groupby(["alpha", "m", "n"]).agg(gap_media=("gap_media", "mean"), gap_melhor=("gap_melhor", "mean"),
                                            gap_cb=("gap_cb", "mean")).reset_index()
    fig, axes = plt.subplots(1, 3, figsize=(10, 3.4), sharey=True)
    for ax, a in zip(axes, (0.25, 0.5, 0.75)):
        for k, m in enumerate((5, 10, 30)):
            s = g[(g.alpha == a) & (g.m == m)]
            ax.plot(s.n, s.gap_media, color=C[k], marker="o", markersize=5, label=f"m = {m}: nossa média")
            ax.plot(s.n, s.gap_cb, color=C[k], marker="o", markersize=5, markerfacecolor="white", linestyle="--",
                    linewidth=1.5, label=f"m = {m}: CB")
        ax.set_title(f"α = {num(a, 2)}", color=TEXT, fontsize=9)
        ax.set_xticks([100, 250, 500])
        ax.set_xlabel("n (itens)")
    axes[0].set_ylabel("gap LP médio (%)")
    axes[-1].legend(fontsize=7, loc="upper right")
    fig.tight_layout()
    save_fig(fig, "gap_vs_n")


def fig_time(pi):
    g = pi.groupby(["m", "n"]).tempo.mean().reset_index()
    fig, ax = plt.subplots(figsize=(6, 3))
    labels = [f"{m}×{n}" for m, n in zip(g.m, g.n)]
    bars = ax.bar(labels, g.tempo, color=C[0], width=0.6)
    for b, v in zip(bars, g.tempo):
        ax.annotate(num(v, 2), (b.get_x() + b.get_width() / 2, v), xytext=(0, 2), textcoords="offset points",
                    ha="center", va="bottom", fontsize=7, color=TEXT)
    ax.set_ylabel("tempo médio por execução (s)")
    ax.tick_params(axis="x", labelsize=7)
    ax.set_xlabel("grupo m×n")
    ax.grid(axis="x", visible=False)
    fig.tight_layout()
    save_fig(fig, "tempo_por_grupo")


# ---------------------------------------------------------------- 4. ablação
def ablation():
    df = load("ablation")
    if df is None:
        return
    d = with_ref(df)
    mat = d.groupby(["instancia", "variant"]).gap_lp.mean().unstack()[VARIANTS]
    tim = d.groupby(["instancia", "variant"]).total_time.mean().unstack()[VARIANTS]
    sd = d[d.variant.isin(VARIANTS[2:])].groupby(["instancia", "variant"]).gap_lp.std(ddof=1).unstack()

    ranks = mat.rank(axis=1, method="average")
    avg_rank = ranks.mean()
    tab = pd.DataFrame({
        "Variante": VARIANTS, "Gap LP médio (%)": mat.mean().values, "Mediana (%)": mat.median().values,
        "DP entre sementes (%)": [sd[v].mean() if v in sd else float("nan") for v in VARIANTS],
        "Posto médio": avg_rank.values, "Tempo médio (s)": tim.mean().values,
    })
    save_table(tab, "ablacao_resumo", {"Posto médio": 2, "Tempo médio (s)": 3})

    fr = stats.friedmanchisquare(*[mat[v] for v in VARIANTS])
    nem = sp.posthoc_nemenyi_friedman(mat.values)
    nem.index = nem.columns = VARIANTS
    nem.reset_index().rename(columns={"index": "variante"}).to_csv(TAB / "ablacao_nemenyi.csv", index=False)
    k, N = len(VARIANTS), len(mat)
    q = {2: 1.960, 3: 2.343, 4: 2.569, 5: 2.728, 6: 2.850, 7: 2.949, 8: 3.031}[k]  # Demšar (2006), α = 0,05
    cd = q * math.sqrt(k * (k + 1) / (6 * N))

    rows, ps = [], []
    for a, b in CHAIN:
        w = stats.wilcoxon(mat[a], mat[b])
        ps.append(w.pvalue)
        rows.append({"Comparação": f"{a} → {b}", "Gap antes (%)": mat[a].mean(), "Gap depois (%)": mat[b].mean(),
                     "Diferença média (p.p.)": (mat[b] - mat[a]).mean(),
                     "Mediana da diferença (p.p.)": (mat[b] - mat[a]).median(),
                     "Melhorou / piorou": f"{int((mat[b] < mat[a]).sum())} / {int((mat[b] > mat[a]).sum())}",
                     "r (rank-biserial)": rank_biserial(mat[a], mat[b]), "p": w.pvalue})
    adj = holm(np.array(ps))
    wt = pd.DataFrame(rows)
    wt["p (Holm)"] = adj
    STATS["ablacao"] = {
        "instancias": int(N), "execucoes": int(len(df)), "inviaveis": int((df.feasible != 1).sum()),
        "friedman": {"chi2": float(fr.statistic), "p": float(fr.pvalue)}, "cd": cd,
        "posto_medio": {v: float(avg_rank[v]) for v in VARIANTS},
        "gap_medio": {v: float(mat[v].mean()) for v in VARIANTS},
        "tempo_medio": {v: float(tim[v].mean()) for v in VARIANTS},
        "wilcoxon_holm": [{**{k2: (float(v2) if isinstance(v2, (float, np.floating)) else v2)
                              for k2, v2 in r.items()}, "p_holm": float(p)} for r, p in zip(rows, adj)],
        "nemenyi_full_vs": {v: float(nem.loc["full", v]) for v in VARIANTS if v != "full"},
        "greedy_ls_vs_rk_pure": {"p": float(stats.wilcoxon(mat.greedy_ls, mat.rk_pure).pvalue)},
    }
    wt["p"] = wt["p"].map(pval)
    wt["p (Holm)"] = wt["p (Holm)"].map(pval)
    save_table(wt, "ablacao_wilcoxon", {"Diferença média (p.p.)": 4, "Mediana da diferença (p.p.)": 4,
                                        "r (rank-biserial)": 2},
               latex_cols=["Comparação", "\\shortstack{Gap\\\\antes (\\%)}", "\\shortstack{Gap\\\\depois (\\%)}",
                           "\\shortstack{Dif.\\\\média}", "\\shortstack{Dif.\\\\mediana}", "\\shortstack{Melhorou\\\\/ piorou}",
                           "$r$", "$p$", "$p$ (Holm)"])
    est = pd.DataFrame([{"Teste": "Friedman (7 variantes, 27 instâncias)", "Estatística": fr.statistic,
                         "p-valor": pval(fr.pvalue), "CD de Nemenyi (α = 0,05)": cd}])
    save_table(est, "ablacao_friedman", {"Estatística": 2, "CD de Nemenyi (α = 0,05)": 3})

    # Boxplot: todas as variantes e zoom nas variantes do BRKGA.
    fig, axes = plt.subplots(1, 2, figsize=(10, 3.6), gridspec_kw={"width_ratios": [7, 5]})
    for ax, vs, title in ((axes[0], VARIANTS, "todas as variantes"),
                          (axes[1], VARIANTS[2:], "só as variantes do BRKGA (zoom)")):
        ax.boxplot([mat[v] for v in vs], tick_labels=vs, widths=0.55, patch_artist=True,
                   boxprops={"facecolor": "white", "edgecolor": C[0], "linewidth": 1.5},
                   medianprops={"color": C[0], "linewidth": 2}, whiskerprops={"color": C[0]},
                   capprops={"color": C[0]}, flierprops={"marker": "o", "markersize": 4, "markeredgecolor": C[0]})
        ax.plot(range(1, len(vs) + 1), [mat[v].mean() for v in vs], linestyle="none", marker="D", markersize=5,
                color=TEXT, label="média")
        ax.set_title(title, fontsize=9, color=TEXT)
        ax.tick_params(axis="x", labelrotation=30, labelsize=8)
        ax.grid(axis="x", visible=False)
    axes[0].set_ylabel("gap LP médio por instância (%)")
    axes[1].legend(fontsize=7, loc="upper right")
    fig.tight_layout()
    save_fig(fig, "ablacao_boxplot")

    fig_cd(avg_rank, cd, N)


def fig_cd(avg_rank, cd, N):
    """Diagrama de diferença crítica (Demšar, 2006)."""
    r = avg_rank.sort_values()
    k = len(r)
    lo, hi = 1, k
    fig, ax = plt.subplots(figsize=(8, 2.2))
    ax.set_xlim(lo - 0.3, hi + 0.3)
    ax.axis("off")
    y0 = 0.8
    ax.plot([lo, hi], [y0, y0], color=TEXT, linewidth=1)
    for t in range(lo, hi + 1):
        ax.plot([t, t], [y0, y0 + 0.03], color=TEXT, linewidth=1)
        ax.text(t, y0 + 0.06, str(t), ha="center", va="bottom", fontsize=8, color=TEXT)
    # Barra do CD.
    ax.plot([lo, lo + cd], [0.97, 0.97], color=TEXT, linewidth=1.5)
    ax.text(lo + cd / 2, 0.99, f"CD = {num(cd, 2)}", ha="center", va="bottom", fontsize=8, color=TEXT)
    # Grupos sem diferença significativa (cliques maximais de postos a menos de CD).
    vals = r.values
    cliques = []
    for i in range(k):
        j = i
        while j + 1 < k and vals[j + 1] - vals[i] < cd:
            j += 1
        if j > i and not any(a <= i and j <= b for a, b in cliques):
            cliques.append((i, j))
    for c, (i, j) in enumerate(cliques):
        yb = y0 - 0.05 - 0.035 * c
        ax.plot([vals[i] - 0.03, vals[j] + 0.03], [yb, yb], color=C[1], linewidth=3, solid_capstyle="round",
                zorder=3)
    # Rótulos abaixo das barras.
    names = list(r.index)
    half = math.ceil(k / 2)
    top = y0 - 0.08 - 0.035 * len(cliques)
    for i, v in enumerate(names):
        x = r[v]
        left = i < half
        ytxt = top - 0.09 * (i if left else k - 1 - i)
        xtxt = lo - 0.2 if left else hi + 0.2
        ax.plot([x, x, xtxt], [y0, ytxt, ytxt], color=TEXT_2, linewidth=0.8, zorder=1)
        ax.text(xtxt + (-0.05 if left else 0.05), ytxt, f"{v} ({num(x, 2)})", ha="right" if left else "left",
                va="center", fontsize=8, color=TEXT)
    ybot = top - 0.09 * (half - 1) - 0.08
    ax.set_ylim(ybot - 0.04, 1.05)
    fig.set_size_inches(8, 2.8 * (1.09 - ybot) / 0.8)  # altura proporcional ao conteúdo
    ax.text(hi + 0.3, ybot, f"postos médios em {N} instâncias (1 = melhor); barras laranja ligam variantes "
            "sem diferença significativa (Nemenyi, α = 0,05)", ha="right", fontsize=6.5, color=TEXT_2)
    save_fig(fig, "ablacao_cd")


# ---------------------------------------------------------------- 5. convergência
def convergence():
    conv_dir = RES / "conv"
    files = sorted(conv_dir.glob("*.csv")) if conv_dir.exists() else []
    if not files:
        print("aviso: sem logs de convergência; seção pulada")
        return
    lp = REF.set_index("instancia").lp
    data = {}
    for f in files:
        # Formato <inst>_<variante>_<semente>; a variante pode ter "_" (rk_pure).
        parts = f.stem.split("_")
        inst, var = parts[0], "_".join(parts[1:-1])
        c = pd.read_csv(f)
        c["gap_best"] = 100 * (lp[inst] - c.melhor) / lp[inst]
        c["gap_elite"] = 100 * (lp[inst] - c.media_elite) / lp[inst]
        data[(inst, var)] = c
    variants = ["rk_pure", "rk_bias", "rk_ls", "full"]

    def panel(ax, inst, elite=True):
        for k, v in enumerate(variants):
            c = data.get((inst, v))
            if c is None:
                continue
            ax.plot(c.evals, c.gap_best, color=C[k], drawstyle="steps-post", label=f"{v}: melhor")
            if elite:
                ax.plot(c.evals, c.gap_elite, color=C[k], linestyle=":", linewidth=1.3, label=f"{v}: média da elite")
        ax.set_xscale("log")
        ax.set_yscale("log")  # rk_pure começa ~10x acima: escala log mostra as variantes boas
        ax.yaxis.set_major_locator(LogLocator(subs=(1.0, 2.0, 5.0)))
        ax.yaxis.set_major_formatter(FuncFormatter(lambda v, _: f"{v:g}".replace(".", ",")))
        ax.yaxis.set_minor_formatter(NullFormatter())
        ax.set_title(inst, fontsize=9, color=TEXT)

    fig, axes = plt.subplots(1, 3, figsize=(10.5, 3.5))
    for ax, inst in zip(axes, ("5.250-00", "10.250-00", "30.250-00")):
        panel(ax, inst)
        ax.set_xlabel("avaliações (log)")
    axes[0].set_ylabel("gap LP (%, log)")
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="lower center", ncol=4, fontsize=7, bbox_to_anchor=(0.5, -0.08))
    fig.tight_layout()
    save_fig(fig, "convergencia")

    fig, axes = plt.subplots(3, 3, figsize=(10.5, 8.5))
    for ax, (m, n) in zip(axes.flat, [(m, n) for m in (5, 10, 30) for n in (100, 250, 500)]):
        panel(ax, f"{m}.{n}-00", elite=False)
    for ax in axes[-1]:
        ax.set_xlabel("avaliações (log)")
    for ax in axes[:, 0]:
        ax.set_ylabel("gap LP do melhor (%, log)")
    handles, labels = axes[0, 0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="lower center", ncol=4, fontsize=7, bbox_to_anchor=(0.5, -0.02))
    fig.tight_layout(rect=(0, 0.03, 1, 1))
    save_fig(fig, "convergencia_todas")

    # Fração do orçamento em que o melhor final foi encontrado.
    last = []
    for (inst, v), c in data.items():
        final_best = c.melhor.iloc[-1]
        first = c[c.melhor == final_best].evals.iloc[0]
        last.append({"instancia": inst, "variante": v, "aval_ate_melhor": int(first),
                     "frac_orcamento": first / c.evals.iloc[-1], "gap_final": c.gap_best.iloc[-1]})
    lt = pd.DataFrame(last).sort_values(["variante", "instancia"])
    lt.to_csv(TAB / "convergencia_resumo.csv", index=False)
    STATS["convergencia"] = {v: {"frac_orcamento_media": float(lt[lt.variante == v].frac_orcamento.mean())}
                             for v in variants}


# ---------------------------------------------------------------- calibração e instâncias
def tuning_tables():
    dec = ROOT / "tuning" / "decisions.json"
    if not dec.exists():
        print("aviso: tuning/decisions.json não existe; tabela de parâmetros pulada")
        return
    d = json.loads(dec.read_text())
    names = {"beta": "β", "P": "P", "pe_pm": "(pe, pm)", "rhoe": "ρe", "pls": "p_ls", "restart": "R"}
    initial = {"P": 200, "pe": 0.20, "pm": 0.15, "rhoe": 0.70, "beta": 1.0, "pls": 0.10, "restart": 200}

    def p_best_vs_initial(st, ini, best):
        """Wilcoxon do menor gap contra o valor inicial (o JSON guarda p contra o escolhido)."""
        if best["valor"] == ini:
            return None
        if st["escolhido"] == ini:
            return best["p_wilcoxon_vs_escolhido"]
        return next(r["p_wilcoxon_vs_escolhido"] for r in st["valores"] if r["valor"] == ini)

    def show(v):
        if len(v) > 1:
            return "(" + ", ".join(f"{x:g}".replace(".", ",") for x in v.values()) + ")"
        return ", ".join(("∞" if (k == "restart" and x == 0) else f"{x:g}".replace(".", ",")) for k, x in v.items())

    rows = []
    for st in d["passos"]:
        keys = list(st["escolhido"].keys())
        ini = {k: initial[k] for k in keys}
        best = min(st["valores"], key=lambda r: r["gap_medio"])
        rows.append({"Parâmetro": names[st["passo"]],
                     "Valores testados": "; ".join(show(r["valor"]) for r in st["valores"]),
                     "Inicial": show(ini), "Final": show(st["escolhido"]),
                     "Gap do final (%)": next(r["gap_medio"] for r in st["valores"] if r["valor"] == st["escolhido"]),
                     "Menor gap (%)": best["gap_medio"],
                     "p (menor vs. inicial)": pval(p_best_vs_initial(st, ini, best))})
    save_table(pd.DataFrame(rows), "parametros", {"Gap do final (%)": 3, "Menor gap (%)": 3},
               spec="l>{\\raggedright\\arraybackslash}p{46mm}lllll")
    t = pd.read_csv(ROOT / "results" / "tuning.csv")
    STATS["calibracao"] = {"execucoes": int(len(t)), "configuracoes": int(t.config.nunique()),
                           "horas": float(t.total_time.sum() / 3600), "final": d["final"],
                           "passos": {st["passo"]: st for st in d["passos"]}}


def instances_table():
    rows = []
    for k, (m, n) in enumerate([(m, n) for m in (5, 10, 30) for n in (100, 250, 500)], 1):
        rows.append({"Arquivo": f"mknapcb{k}", "m": m, "n": n, "α (idx)": "0,25 (0–9); 0,50 (10–19); 0,75 (20–29)",
                     "Instâncias": 30, "Uso": "calibração: 9, 19, 29; ablação: 0, 10, 20; teste: todas"})
    save_table(pd.DataFrame(rows), "instancias",
               spec="lcc>{\\raggedright\\arraybackslash}p{40mm}c>{\\raggedright\\arraybackslash}p{40mm}")


def write_macros():
    """report/tab/numeros.tex: um \\newcommand por número citado no texto do relatório."""
    out = []

    def mac(name, value, d=3):
        if isinstance(value, str):
            txt = value
        elif isinstance(value, (int, np.integer)):
            txt = str(int(value))
        else:
            txt = num(float(value), d)
        out.append(f"\\newcommand{{\\{name}}}{{{txt}}}")

    def ptex(p):
        return "$<0{,}001$" if p < 0.001 else num(p, 3)

    if "validacao" in STATS:
        v = STATS["validacao"]
        mac("valExec", v["execucoes"]); mac("valAcertos", v["acertos"]); mac("valAvalMax", v["aval_ate_melhor_max"])
    if "final" in STATS:
        f = STATS["final"]
        for k, n in [("gap_melhor", "finGapMelhor"), ("gap_media", "finGapMedia"), ("gap_dp", "finGapDp"),
                     ("gap_cb", "finGapCB"), ("gap_melhor_sem_calib", "finGapMelhorSemCalib"),
                     ("gap_cb_sem_calib", "finGapCBSemCalib")]:
            mac(n, f[k])
        for k, n in [("superou", "finSuperou"), ("igualou", "finIgualou"), ("perdeu", "finPerdeu"),
                     ("execucoes", "finExec"), ("inviaveis", "finInviaveis")]:
            mac(n, f[k])
        mac("finAcerto", f["acerto_medio"], 1); mac("finTempoMedio", f["tempo_medio"], 2)
        mac("finTempoTotalH", f["tempo_total_h"], 2)
        mac("finAvalAteMelhor", f["aval_ate_melhor_media"], 0)
        mac("finFracUltimoQuarto", 100 * f["frac_aval_ate_melhor_ultimo_quarto"], 1)
        w = f["wilcoxon_melhor_vs_cb"]
        mac("finWilP", ptex(w["p"])); mac("finWilMediana", w["mediana_dif"], 4); mac("finWilMedia", w["media_dif"], 4)
        mac("finWilMenor", w["inst_melhor_gap_menor"]); mac("finWilIguais", w["inst_iguais"])
        mac("finWilPior", w["inst_pior"]); mac("finWilRB", w["rank_biserial"], 2)
        mac("finWilMediaP", ptex(f["wilcoxon_media_vs_cb"]["p"]))
        mac("finWilMediaMediana", f["wilcoxon_media_vs_cb"]["mediana_dif"], 4)
        mac("finDpMaxInst", f["gap_dp_max"]["instancia"]); mac("finDpMax", f["gap_dp_max"]["dp"])
        for a, L in ((0.25, "A"), (0.5, "B"), (0.75, "C")):
            s = f[f"alpha_{a}"]
            mac(f"finAlpha{L}Gap", s["gap_melhor"]); mac(f"finAlpha{L}CB", s["gap_cb"])
            mac(f"finAlpha{L}Sup", s["superou"]); mac(f"finAlpha{L}Perd", s["perdeu"])
        for m, L in ((5, "A"), (10, "B"), (30, "C")):
            s = f[f"m_{m}"]
            mac(f"finM{L}Gap", s["gap_melhor"]); mac(f"finM{L}CB", s["gap_cb"])
            mac(f"finM{L}Sup", s["superou"]); mac(f"finM{L}Perd", s["perdeu"])
    if "ablacao" in STATS:
        a = STATS["ablacao"]
        names = {"greedy": "Greedy", "greedy_ls": "GreedyLs", "rk_pure": "RkPure", "rk_bias": "RkBias",
                 "rk_seed": "RkSeed", "rk_ls": "RkLs", "full": "Full"}
        for v, n in names.items():
            mac(f"abGap{n}", a["gap_medio"][v]); mac(f"abRank{n}", a["posto_medio"][v], 2)
            mac(f"abTempo{n}", a["tempo_medio"][v], 2)
        mac("abFriedmanChi", a["friedman"]["chi2"], 1); mac("abFriedmanP", ptex(a["friedman"]["p"]))
        mac("abCD", a["cd"], 2); mac("abExec", a["execucoes"])
        for r, L in zip(a["wilcoxon_holm"], "ABCD"):
            mac(f"abDif{L}", r["Diferença média (p.p.)"], 3); mac(f"abPHolm{L}", ptex(r["p_holm"]))
            mac(f"abR{L}", r["r (rank-biserial)"], 2); mac(f"abMelhorou{L}", r["Melhorou / piorou"])
        mac("abGreedyLsVsRkPureP", ptex(a["greedy_ls_vs_rk_pure"]["p"]))
    if "convergencia" in STATS:
        for v, n in (("rk_pure", "RkPure"), ("rk_bias", "RkBias"), ("rk_ls", "RkLs"), ("full", "Full")):
            mac(f"conv{n}", 100 * STATS["convergencia"][v]["frac_orcamento_media"], 0)
    if "baseline" in STATS:
        mac("baseGreedy", STATS["baseline"]["gap_greedy"]); mac("baseGreedyLs", STATS["baseline"]["gap_greedy_ls"])
    if "calibracao" in STATS:
        c = STATS["calibracao"]
        mac("calExec", c["execucoes"]); mac("calConfigs", c["configuracoes"]); mac("calHoras", c["horas"], 2)
    (TAB / "numeros.tex").write_text("% Gerado por scripts/analyze.py; não editar à mão.\n" + "\n".join(out) + "\n")


# ---------------------------------------------------------------- linha de base
def baseline():
    b = RES / "baseline_greedy.csv"
    if b.exists():
        d = pd.read_csv(b)
        STATS["baseline"] = {"gap_greedy": float(d.gap_lp_greedy.mean()), "gap_greedy_ls": float(d.gap_lp_greedy_ls.mean())}


def main():
    TAB.mkdir(parents=True, exist_ok=True)
    FIG.mkdir(parents=True, exist_ok=True)
    validation()
    final()
    ablation()
    convergence()
    baseline()
    tuning_tables()
    instances_table()
    write_macros()
    (TAB / "estatisticas.json").write_text(json.dumps(STATS, indent=2, ensure_ascii=False, default=float))
    print(json.dumps(STATS, indent=1, ensure_ascii=False, default=float)[:3000])
    print(f"tabelas em {TAB}, figuras em {FIG}")


if __name__ == "__main__":
    main()
