#!/usr/bin/env bash
# Executa um experimento do plano (Seção 7 do relatório), UMA execução por vez (sem paralelismo),
# com retomada: combinações (instancia, variant, seed) já presentes no CSV são puladas.
#
# uso: scripts/run_experiments.sh {validation|convergence|ablation|final}
#
# Saídas: results/<experimento>.csv (cabeçalho uma vez só), results/<experimento>.err (falhas),
#         results/conv/<instancia>_<variante>_<semente>.csv (só no experimento convergence).
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$ROOT/build/mkp_brkga"
DATA="$ROOT/data"
EXP="${1:-}"
MAX_EVALS="${MAX_EVALS:-80000}"   # orçamento do teste final (Seção 6 do relatório)
HEADER="instancia,m,n,alpha,idx,variant,seed,best,evals_to_best,time_to_best,total_time,total_evals,generations,feasible"

case "$EXP" in validation|convergence|ablation|final) ;; *)
    echo "uso: $0 {validation|convergence|ablation|final}" >&2; exit 2 ;;
esac
[[ -x "$BIN" ]] || { echo "ERRO: compile antes ($BIN não existe)" >&2; exit 1; }

declare -a MS=(0 5 5 5 10 10 10 30 30 30) NS=(0 100 250 500 100 250 500 100 250 500)
STOCH=(rk_pure rk_bias rk_seed rk_ls full)

# Gera a lista de execuções: "arquivo índice variante semente nome_da_instância"
jobs() {
    case "$EXP" in
    validation)
        for k in 0 1 2 3 4 5 6; do for s in $(seq 1 10); do
            echo "mknap1 $k full $s mknap1-$k"; done; done ;;
    convergence)
        for f in $(seq 1 9); do for v in rk_pure rk_bias rk_ls full; do
            echo "mknapcb$f 0 $v 1 ${MS[$f]}.${NS[$f]}-00"; done; done ;;
    ablation)
        for f in $(seq 1 9); do for i in 0 10 20; do
            name=$(printf "%d.%d-%02d" "${MS[$f]}" "${NS[$f]}" "$i")
            echo "mknapcb$f $i greedy 0 $name"
            echo "mknapcb$f $i greedy_ls 0 $name"
            for v in "${STOCH[@]}"; do for s in 1 2 3 4 5; do echo "mknapcb$f $i $v $s $name"; done; done
        done; done ;;
    final)
        for f in $(seq 1 9); do for i in $(seq 0 29); do
            name=$(printf "%d.%d-%02d" "${MS[$f]}" "${NS[$f]}" "$i")
            for s in $(seq 1 10); do echo "mknapcb$f $i full $s $name"; done
        done; done ;;
    *)
        echo "uso: $0 {validation|convergence|ablation|final}" >&2; exit 2 ;;
    esac
}

OUT="$ROOT/results/$EXP.csv"
ERR="$ROOT/results/$EXP.err"
mkdir -p "$ROOT/results"
[[ "$EXP" == convergence ]] && mkdir -p "$ROOT/results/conv"
[[ -s "$OUT" ]] || echo "$HEADER" > "$OUT"
touch "$ERR"

# Combinações já feitas (retomada).
declare -A DONE=()
while IFS=, read -r inst _ _ _ _ var seed _; do
    [[ "$inst" == instancia ]] && continue
    DONE["$inst|$var|$seed"]=1
done < "$OUT"

mapfile -t ALL < <(jobs)
N=${#ALL[@]}
todo=0
for j in "${ALL[@]}"; do read -r _ _ v s name <<<"$j"; [[ -z "${DONE[$name|$v|$s]:-}" ]] && todo=$((todo + 1)); done
echo "[$EXP] $N execuções no plano, ${#DONE[@]} já feitas, $todo a fazer (max_evals=$MAX_EVALS)"

t0=$(date +%s); ran=0; k=0
for j in "${ALL[@]}"; do
    k=$((k + 1))
    read -r file idx var seed name <<<"$j"
    [[ -n "${DONE[$name|$var|$seed]:-}" ]] && continue
    args=(--file "$DATA/$file.txt" --index "$idx" --variant "$var" --max-evals "$MAX_EVALS")
    [[ "$var" != greedy && "$var" != greedy_ls ]] && args+=(--seed "$seed")
    [[ "$EXP" == convergence ]] && args+=(--conv-log "$ROOT/results/conv/${name}_${var}_${seed}.csv")
    if line=$("$BIN" "${args[@]}" 2>>"$ERR"); then
        echo "$line" >> "$OUT"
    else
        echo "FALHA ($?): $BIN ${args[*]}" >> "$ERR"
    fi
    ran=$((ran + 1))
    if (( ran % 10 == 0 || ran == todo )); then
        now=$(date +%s); el=$((now - t0))
        eta=$(( el * (todo - ran) / ran ))
        printf "[%s] %d/%d  decorrido %dm%02ds  restante ~%dm%02ds\n" "$EXP" "$k" "$N" \
            $((el / 60)) $((el % 60)) $((eta / 60)) $((eta % 60))
    fi
done
echo "[$EXP] concluído: $(($(wc -l < "$OUT") - 1)) linhas em $OUT; erros: $(wc -l < "$ERR") linhas em $ERR"
