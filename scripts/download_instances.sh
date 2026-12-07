#!/usr/bin/env bash
# Baixa as instâncias da OR-Library (Beasley) para data/.
# Idempotente: não baixa de novo arquivos que já existem e não estão vazios.
set -euo pipefail

BASE_URL="http://people.brunel.ac.uk/~mastjjb/jeb/orlib/files"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEST="$ROOT/data"
FILES=(mknap1.txt mknapcb1.txt mknapcb2.txt mknapcb3.txt mknapcb4.txt
       mknapcb5.txt mknapcb6.txt mknapcb7.txt mknapcb8.txt mknapcb9.txt mkcbres.txt)

if command -v curl >/dev/null 2>&1; then
    fetch() { curl -fsSL --retry 3 -o "$2" "$1"; }
elif command -v wget >/dev/null 2>&1; then
    fetch() { wget -q --tries=3 -O "$2" "$1"; }
else
    echo "ERRO: é preciso curl ou wget para baixar as instâncias." >&2
    exit 1
fi

mkdir -p "$DEST"
falhas=0
for f in "${FILES[@]}"; do
    alvo="$DEST/$f"
    if [[ -s "$alvo" ]]; then
        echo "[ok]     $f (já existe)"
        continue
    fi
    tmp="$alvo.part"
    if fetch "$BASE_URL/$f" "$tmp" && [[ -s "$tmp" ]]; then
        mv "$tmp" "$alvo"
        echo "[baixou] $f"
    else
        rm -f "$tmp"
        echo "ERRO: falha ao baixar $BASE_URL/$f" >&2
        falhas=$((falhas + 1))
    fi
done

if (( falhas > 0 )); then
    echo "ERRO: $falhas arquivo(s) não foram baixados. Verifique a conexão e rode de novo." >&2
    exit 1
fi
echo "Instâncias completas em $DEST"
