#!/usr/bin/env bash
# Mesma semente -> mesmo CSV (sem as colunas de tempo 10 e 11); sementes diferentes -> CSVs diferentes.
set -euo pipefail
BIN="$1"; DATA="$2"
strip() { cut -d, -f1-9,12-; }
run() { "$BIN" --file "$DATA/mknapcb7.txt" --index 0 --max-evals 5000 --seed "$1" --variant "$2" | strip; }
for v in rk_pure rk_bias rk_seed rk_ls full; do
    a=$(run 3 "$v"); b=$(run 3 "$v")
    [[ "$a" == "$b" ]] || { echo "FALHA: $v semente 3 não reprodutível"; echo "$a"; echo "$b"; exit 1; }
done
diff=0
for s in 2 3 4 5; do [[ "$(run 1 full)" != "$(run "$s" full)" ]] && diff=$((diff + 1)); done
(( diff >= 3 )) || { echo "FALHA: sementes diferentes deram resultados iguais demais"; exit 1; }
echo "cli_reproducibility: ok"
