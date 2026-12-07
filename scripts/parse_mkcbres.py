#!/usr/bin/env python3
"""Converte data/mkcbres.txt (Chu & Beasley) em data/reference.csv.

Colunas: instancia,file,m,n,alpha,idx,bks_cb,lp

Também confirma o mapeamento arquivo -> (m, n) lendo os cabeçalhos de cada
problema em data/mknapcbK.txt (leitura por tokens), quando os arquivos existem.
"""
import argparse
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Mapeamento arquivo mknapcbK -> (m, n) das instâncias de Chu & Beasley.
FILE_OF = {
    (5, 100): "mknapcb1", (5, 250): "mknapcb2", (5, 500): "mknapcb3",
    (10, 100): "mknapcb4", (10, 250): "mknapcb5", (10, 500): "mknapcb6",
    (30, 100): "mknapcb7", (30, 250): "mknapcb8", (30, 500): "mknapcb9",
}
LINE_RE = re.compile(r"^(\d+)\.(\d+)-(\d+)\s+(\S+)$")


def die(msg):
    sys.exit(f"ERRO: {msg}")


def alpha_of(idx):
    return 0.25 if idx < 10 else (0.50 if idx < 20 else 0.75)


def parse_mkcbres(path):
    bks, lp = {}, {}
    table = bks
    for raw in path.read_text().splitlines():
        line = raw.strip()
        if "LP optimal" in line:
            table = lp
            continue
        mt = LINE_RE.match(line)
        if not mt:
            continue
        m, n, idx = int(mt[1]), int(mt[2]), int(mt[3])
        key = (m, n, idx)
        if key in table:
            die(f"linha duplicada em {path.name}: {line}")
        table[key] = float(mt[4])
    return bks, lp


def check_instance_file(path, m_exp, n_exp):
    """Percorre o arquivo por tokens e confere K=30 e (n, m) de cada problema."""
    tok = path.read_text().split()
    pos = 0
    k = int(tok[pos]); pos += 1
    if k != 30:
        die(f"{path.name}: esperava 30 problemas, achou {k}")
    for p in range(k):
        n, m = int(tok[pos]), int(tok[pos + 1]); pos += 3
        if (m, n) != (m_exp, n_exp):
            die(f"{path.name} problema {p}: (m,n)=({m},{n}), esperado ({m_exp},{n_exp})")
        pos += n + m * n + m
    if pos != len(tok):
        die(f"{path.name}: {len(tok) - pos} tokens sobrando no fim do arquivo")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--input", type=Path, default=ROOT / "data" / "mkcbres.txt")
    ap.add_argument("--output", type=Path, default=ROOT / "data" / "reference.csv")
    args = ap.parse_args()

    if not args.input.exists():
        die(f"{args.input} não existe; rode scripts/download_instances.sh")
    bks, lp = parse_mkcbres(args.input)

    if len(bks) != 270 or len(lp) != 270:
        die(f"esperava 270 BKS e 270 LP, achou {len(bks)} e {len(lp)}")
    if set(bks) != set(lp):
        die("as tabelas BKS e LP não têm as mesmas instâncias")

    rows = []
    for (m, n, idx) in sorted(bks):
        if (m, n) not in FILE_OF:
            die(f"combinação m={m}, n={n} fora do mapeamento")
        if not 0 <= idx <= 29:
            die(f"índice fora de 0..29: {m}.{n}-{idx:02d}")
        b, l = bks[(m, n, idx)], lp[(m, n, idx)]
        if not b <= l:
            die(f"{m}.{n}-{idx:02d}: bks_cb={b} > lp={l}")
        rows.append({
            "instancia": f"{m}.{n}-{idx:02d}", "file": FILE_OF[(m, n)],
            "m": m, "n": n, "alpha": f"{alpha_of(idx):.2f}", "idx": idx,
            "bks_cb": f"{b:.0f}" if b.is_integer() else repr(b), "lp": repr(l),
        })

    # Confirma o mapeamento lendo os próprios arquivos de instâncias.
    checked = 0
    for (m, n), fname in FILE_OF.items():
        fpath = ROOT / "data" / f"{fname}.txt"
        if fpath.exists():
            check_instance_file(fpath, m, n)
            checked += 1
    if checked < len(FILE_OF):
        print(f"aviso: só {checked}/9 arquivos mknapcb conferidos (faltam arquivos em data/)",
              file=sys.stderr)

    with args.output.open("w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=list(rows[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(rows)
    print(f"{args.output}: {len(rows)} instâncias; mapeamento conferido em {checked}/9 arquivos")


if __name__ == "__main__":
    main()
