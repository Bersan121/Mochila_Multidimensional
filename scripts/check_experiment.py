#!/usr/bin/env python3
"""Confere um experimento: nº de linhas esperado, combinações únicas, feasible sempre 1 e .err vazio."""
import sys
from pathlib import Path

import pandas as pd

ROOT = Path(__file__).resolve().parent.parent
EXPECTED = {"validation": 70, "convergence": 36, "ablation": 27 * (2 + 5 * 5), "final": 270 * 10}

exp = sys.argv[1]
df = pd.read_csv(ROOT / "results" / f"{exp}.csv")
err = (ROOT / "results" / f"{exp}.err").read_text()
ok = True
dups = df.duplicated(["instancia", "variant", "seed"]).sum()
print(f"{exp}: {len(df)} linhas (esperado {EXPECTED[exp]}), duplicadas {dups}, "
      f"feasible={sorted(df.feasible.unique())}, .err {len(err.splitlines())} linhas")
if len(df) != EXPECTED[exp] or dups or set(df.feasible) != {1} or err.strip():
    ok = False
if exp == "validation":
    ref = {0: 3800, 1: 8706.1, 2: 4015, 3: 6120, 4: 12400, 5: 10618, 6: 16537}
    df["opt"] = df.idx.map(ref)
    hit = df.groupby("instancia").apply(lambda g: (abs(g.best - g.opt) < 1e-6).mean(), include_groups=False)
    print(hit.to_string())
    if (hit < 1).any():
        ok = False
        print("ATENÇÃO: a validação não atingiu o ótimo em todas as execuções")
if exp == "convergence":
    n = len(list((ROOT / "results" / "conv").glob("*.csv")))
    print(f"logs de convergência: {n}")
    ok = ok and n == 36
print("OK" if ok else "PROBLEMA")
sys.exit(0 if ok else 1)
