#!/usr/bin/env python3
"""Calibração sequencial um-fator-por-vez do BRKGA (docs/03, seção 4, opção B).

Ordem: beta -> P -> (pe, pm) -> rhoe -> p_ls -> R. Cada passo parte da melhor
configuração dos passos anteriores. Uma execução por vez (sem paralelismo), com
retomada: combinações (configuração, instância, semente) já gravadas em
results/tuning.csv são puladas.

Regra de escolha (docs/03 §4.6): o valor de menor gap LP médio substitui o
valor inicial (recomendado pela literatura) só se o teste de Wilcoxon pareado
sobre os gaps médios por instância (27 pares) der p < 0,05; senão é empate e o
valor inicial é mantido. O desvio-padrão entre sementes é registrado como
informação.
"""
import argparse
import csv
import json
import math
import subprocess
import sys
import time
from pathlib import Path

import pandas as pd
from scipy.stats import wilcoxon

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / "build" / "mkp_brkga"
OUT = ROOT / "results" / "tuning.csv"
DECISIONS = ROOT / "tuning" / "decisions.json"

SEEDS = [101, 102]
IDX = [9, 19, 29]
FILES = [f"mknapcb{k}" for k in range(1, 10)]
MAX_EVALS = 40000  # metade do max_evals do teste final (80 000), logs/resumo_03.md
COST_US = 46.9     # custo médio por avaliação medido na etapa 03 (full)

# Valores iniciais (docs/02 §10). São o ponto de partida e a referência da literatura.
INITIAL = {"P": 200, "pe": 0.20, "pm": 0.15, "rhoe": 0.70, "beta": 1.0, "pls": 0.10, "restart": 200}
STEPS = [
    ("beta", [{"beta": v} for v in (0.0, 0.5, 1.0, 2.0)]),
    ("P", [{"P": v} for v in (100, 200, 400)]),
    ("pe_pm", [{"pe": pe, "pm": pm} for pe in (0.10, 0.20, 0.25) for pm in (0.05, 0.15, 0.20)]),
    ("rhoe", [{"rhoe": v} for v in (0.6, 0.7, 0.8)]),
    ("pls", [{"pls": v} for v in (0.0, 0.05, 0.10, 0.30)]),
    ("restart", [{"restart": v} for v in (100, 200, 0)]),  # 0 = sem reinício (R = ∞)
]
PARAMS = ["P", "pe", "pm", "rhoe", "beta", "pls", "restart"]
BIN_COLS = ["instancia", "m", "n", "alpha", "idx", "variant", "seed", "best", "evals_to_best", "time_to_best",
            "total_time", "total_evals", "generations", "feasible"]
COLS = ["step", "config"] + PARAMS + BIN_COLS + ["lp", "gap_lp"]


def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)


def config_key(cfg):
    return ";".join(f"{p}={cfg[p]:g}" for p in PARAMS)


def load_done():
    if not OUT.exists():
        return pd.DataFrame(columns=COLS)
    return pd.read_csv(OUT)


def run_one(cfg, fname, idx, seed):
    cmd = [str(BIN), "--file", str(ROOT / "data" / f"{fname}.txt"), "--index", str(idx), "--seed", str(seed),
           "--variant", "full", "--max-evals", str(MAX_EVALS),
           "--P", str(cfg["P"]), "--pe", str(cfg["pe"]), "--pm", str(cfg["pm"]), "--rhoe", str(cfg["rhoe"]),
           "--beta", str(cfg["beta"]), "--pls", str(cfg["pls"]), "--restart", str(cfg["restart"])]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"falhou ({r.returncode}): {' '.join(cmd)}\n{r.stderr}")
    row = dict(zip(BIN_COLS, r.stdout.strip().split(",")))
    if row["feasible"] != "1":
        raise RuntimeError(f"solução inviável: {' '.join(cmd)}")
    return row


ALPHA = 0.05


def paired_p(a, b):
    """p-valor do Wilcoxon pareado (bilateral) entre gaps médios por instância."""
    a, b = a.align(b)
    diff = (a - b).round(12)
    if (diff == 0).all():
        return 1.0
    return float(wilcoxon(a, b).pvalue)


def stats(df, cfg):
    d = df[df.config == config_key(cfg)]
    per_inst = d.groupby("instancia").gap_lp
    sd_seed = math.sqrt(per_inst.var(ddof=1).mean()) if len(SEEDS) > 1 else 0.0
    return {"mean": d.gap_lp.mean(), "sd_seed": sd_seed, "time": d.total_time.mean(), "runs": len(d),
            "per_inst": per_inst.mean()}


def main():
    global MAX_EVALS, OUT, DECISIONS
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--estimate", action="store_true", help="só imprime a estimativa de tempo")
    ap.add_argument("--max-evals", type=int, default=MAX_EVALS, help="só para teste rápido")
    ap.add_argument("--out", type=Path, default=OUT, help="só para teste rápido")
    ap.add_argument("--decisions", type=Path, default=DECISIONS, help="só para teste rápido")
    args = ap.parse_args()
    MAX_EVALS, OUT, DECISIONS = args.max_evals, args.out, args.decisions

    ref = pd.read_csv(ROOT / "data" / "reference.csv").set_index("instancia")
    jobs_per_cfg = len(FILES) * len(IDX) * len(SEEDS)
    distinct = 1 + sum(len(v) - 1 for _, v in STEPS)  # cada passo repete o incumbente
    est = distinct * jobs_per_cfg * MAX_EVALS * COST_US * 1e-6
    log(f"estimativa: {distinct} configurações x {jobs_per_cfg} execuções x {MAX_EVALS} avaliações "
        f"x {COST_US} µs ≈ {est / 60:.0f} min")
    if args.estimate:
        return
    if not BIN.exists():
        sys.exit(f"ERRO: {BIN} não existe; compile antes")

    df = load_done()
    write_header = not OUT.exists()
    fh = OUT.open("a", newline="")
    w = csv.DictWriter(fh, fieldnames=COLS, lineterminator="\n")
    if write_header:
        w.writeheader()
        fh.flush()

    incumbent = dict(INITIAL)
    decisions = []
    t_start = time.time()
    runs_done_now = 0
    for step, variants in STEPS:
        cfgs = [{**incumbent, **v} for v in variants]
        todo = [(c, f, i, s) for c in cfgs for f in FILES for i in IDX for s in SEEDS]
        done_keys = set(zip(df.config, df.instancia, df.seed.astype(int)))
        log(f"passo {step}: {len(cfgs)} configurações")
        for k, (cfg, f, i, s) in enumerate(todo, 1):
            key = config_key(cfg)
            m, n = {1: (5, 100), 2: (5, 250), 3: (5, 500), 4: (10, 100), 5: (10, 250), 6: (10, 500),
                    7: (30, 100), 8: (30, 250), 9: (30, 500)}[int(f[-1])]
            name = f"{m}.{n}-{i:02d}"
            if (key, name, s) in done_keys:
                continue
            row = run_one(cfg, f, i, s)
            lp = float(ref.loc[row["instancia"], "lp"])
            row.update({"step": step, "config": key, **{p: cfg[p] for p in PARAMS}, "lp": lp,
                        "gap_lp": 100 * (lp - float(row["best"])) / lp})
            w.writerow(row)
            fh.flush()
            done_keys.add((key, name, s))
            runs_done_now += 1
            if runs_done_now % 27 == 0:
                el = time.time() - t_start
                log(f"  {step} {k}/{len(todo)}  {key}  decorrido {el / 60:.1f} min")
        df = load_done()

        # Escolha do passo.
        rows = []
        for v, cfg in zip(variants, cfgs):
            st = stats(df, cfg)
            rows.append((v, cfg, st))
        best_row = min(rows, key=lambda r: r[2]["mean"])
        initial_vals = {p: INITIAL[p] for p in variants[0]}
        init_row = next(r for r in rows if all(r[1][p] == initial_vals[p] for p in initial_vals))
        if best_row is init_row:
            chosen, rule = init_row, "menor gap médio (é o valor inicial)"
        else:
            p_best = paired_p(best_row[2]["per_inst"], init_row[2]["per_inst"])
            if p_best < ALPHA:
                chosen, rule = best_row, f"menor gap médio e melhor que o inicial (Wilcoxon p = {p_best:.2g})"
            else:
                chosen, rule = init_row, f"empate com o valor inicial (Wilcoxon p = {p_best:.2g} >= {ALPHA})"
        summary = []
        for v, cfg, st in rows:
            p_w = None
            if cfg is not chosen[1]:
                p_w = paired_p(st["per_inst"], chosen[2]["per_inst"])
            summary.append({"valor": v, "gap_medio": st["mean"], "dp_sementes": st["sd_seed"],
                            "tempo_medio": st["time"], "execucoes": st["runs"], "p_wilcoxon_vs_escolhido": p_w})
        decisions.append({"passo": step, "escolhido": chosen[0], "regra": rule,
                          "valores": summary})
        for r in summary:
            log(f"  {r['valor']}: gap {r['gap_medio']:.4f}  dp {r['dp_sementes']:.4f}  t {r['tempo_medio']:.2f}s"
                f"  p={r['p_wilcoxon_vs_escolhido']}")
        incumbent = chosen[1]
        log(f"  escolhido {chosen[0]} ({rule})")
        DECISIONS.write_text(json.dumps({"final": incumbent, "passos": decisions}, indent=2, ensure_ascii=False))

    fh.close()
    log(f"configuração final: {incumbent}")
    log(f"tempo total desta sessão: {(time.time() - t_start) / 60:.1f} min")


if __name__ == "__main__":
    main()
