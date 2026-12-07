#!/usr/bin/env python3
"""Confere data/reference.csv contra a tabela da seção 5 de docs/01 (gap LP de Chu & Beasley)."""
import sys
from pathlib import Path

import pandas as pd

ROOT = Path(__file__).resolve().parent.parent
df = pd.read_csv(ROOT / "data" / "reference.csv")
df["gap_lp"] = 100 * (df["lp"] - df["bks_cb"]) / df["lp"]

tab = df.pivot_table(index=["m", "n"], columns="alpha", values="gap_lp", aggfunc="mean")
tab["media"] = tab.mean(axis=1)
print(tab.round(3).to_string())

geral = df["gap_lp"].mean()
g30 = df[(df.m == 30) & (df.n == 100) & (df.alpha == 0.25)]["gap_lp"].mean()
print(f"\nlinhas: {len(df)}")
print(f"gap LP médio geral:          {geral:.3f}  (esperado 0.541)")
print(f"gap LP médio 30x100, a=0.25: {g30:.3f}  (esperado 2.914)")

ok = len(df) == 270 and round(geral, 3) == 0.541 and round(g30, 3) == 2.914
print("OK" if ok else "DIVERGÊNCIA")
sys.exit(0 if ok else 1)
