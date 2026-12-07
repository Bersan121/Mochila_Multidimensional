# BRKGA para a Mochila Multidimensional (MKP 0-1)

Trabalho 2 de DCC136 – Inteligência Computacional (UFJF, 2026.3), Grupo 3:
**Gustavo Bersan** e **Vinícius Latini**.

Repositório: <https://github.com/Bersan121/Mochila_Multidimensional>

## Objetivo

Resolver o Problema da Mochila Multidimensional 0-1 com um Algoritmo Genético de
chaves aleatórias (BRKGA, *Biased Random-Key Genetic Algorithm*) em C++17, com o
gerador Mersenne Twister (`std::mt19937_64`). As instâncias são as da OR-Library:
`mknap1` (validação, ótimos conhecidos) e as 270 de Chu & Beasley
(`mknapcb1`–`mknapcb9`). O comparador é o GA de Chu & Beasley (1998), com os valores
de `mkcbres.txt`; a métrica principal é o gap para a relaxação LP.

## Dependências

- `g++` ≥ 9 (C++17);
- Python ≥ 3.10 com o módulo `venv` (no Ubuntu: `sudo apt install python3-venv`);
- `./setup_env.sh`: cria a `.venv` com o `cmake` e as bibliotecas Python
  (pandas, scipy, matplotlib, scikit-posthocs) nas versões de `requirements.txt`, as mesmas usadas nos
  experimentos. `./setup_env.sh --check` só confere.

A pasta `.venv` **não** está no repositório (é local e depende da máquina): depois de clonar, rode
`./setup_env.sh` uma vez para criá-la. Todos os comandos abaixo usam `.venv/bin/python` e `.venv/bin/cmake`; quem
já tiver cmake ≥ 3.16 e as bibliotecas no sistema pode usar `cmake` e `python3` no lugar.
- `curl` ou `wget` para baixar as instâncias.

## Compilar

```bash
./setup_env.sh                       # uma vez, após clonar: cria a .venv
.venv/bin/cmake -B build -DCMAKE_BUILD_TYPE=Release
.venv/bin/cmake --build build
./build/mkp_tests                    # testes de unidade
```

Gera `build/mkp_brkga` (algoritmo), `build/mkp_baseline` (linha de base) e
`build/mkp_tests` (testes: leitura, verificador, enumeração exaustiva, guloso, BL, RNG).

## Instâncias e valores de referência

As instâncias já estão versionadas em `data/`. Para baixá-las de novo (o script
não baixa o que já existe):

```bash
./scripts/download_instances.sh                  # data/mknap1.txt, mknapcb1-9.txt, mkcbres.txt
.venv/bin/python scripts/parse_mkcbres.py        # data/mkcbres.txt -> data/reference.csv
.venv/bin/python scripts/check_reference.py      # confere os gaps LP de Chu & Beasley (0,541 no geral)
```

`data/reference.csv` tem uma linha por instância:
`instancia,file,m,n,alpha,idx,bks_cb,lp` (ex.: `5.100-07` está em `mknapcb1`, índice 7).

## Linha de base: guloso e guloso + busca local

```bash
./build/mkp_baseline --csv results/baseline_greedy.csv
```

Imprime o gap LP médio do guloso por eficiência (`greedy`) e do guloso + busca
local ADD/SWAP 1-1 (`greedy_ls`) por arquivo `mknapcb`, conferindo cada solução
com o verificador independente; `--csv` grava o resultado por instância.

## Exemplos de execução

Uma execução por chamada; a saída é uma linha CSV (`--header` imprime o cabeçalho):
`instancia,m,n,alpha,idx,variant,seed,best,evals_to_best,time_to_best,total_time,total_evals,generations,feasible`.
A melhor solução é sempre conferida pelo verificador independente (`feasible=1`); se falhar, o programa aborta.

```bash
B=./build/mkp_brkga; F="--file data/mknapcb1.txt --index 0"

$B $F --variant greedy                       # guloso por eficiência (determinístico)
$B $F --variant greedy_ls                    # guloso + busca local
$B $F --variant rk_pure --seed 1 --max-evals 100000   # BRKGA com D1, sem extras
$B $F --variant rk_bias --seed 1 --max-evals 100000   # + D2 (viés de eficiência β)
$B $F --variant rk_seed --seed 1 --max-evals 100000   # + semeadura gulosa
$B $F --variant rk_ls   --seed 1 --max-evals 100000   # + busca local (p_ls e no melhor global)
$B $F --variant full    --seed 1 --max-evals 100000 --header \
      --conv-log results/conv/5.100-00_full_1.csv     # + ajuste lamarckiano, reinício, duplicatas
```

A variante só define os padrões; flags explícitas prevalecem (ex.: `--variant full --beta 2 --P 400`).
Principais flags: `--P --pe --pm --rhoe --beta --pls --ls-passes --ls-best --seeding --lamarck --restart --dedup`,
`--max-evals`, `--time-limit`, `--lp`/`--no-lp-stop` (por padrão, para ao atingir ⌊LP⌋ lido de
`data/reference.csv`). Lista completa: `./build/mkp_brkga --help`.

Testes: `./build/mkp_tests` ou, para incluir o teste de reprodutibilidade pela CLI, `cd build && ../.venv/bin/ctest`.

## Reproduzir os experimentos e a análise

Tudo roda em sequência (uma execução por vez). Parâmetros finais e justificativas: Seção 6 do relatório (`report/relatorio.pdf`).

```bash
.venv/bin/python scripts/tune.py                 # calibração (~30 min) -> results/tuning.csv, tuning/decisions.json
.venv/bin/python scripts/plot_tuning.py          # report/fig/tuning_*.png
./scripts/write_env.sh                           # results/ambiente.txt
for e in validation convergence ablation final; do
    ./scripts/run_experiments.sh $e              # results/<e>.csv, com retomada (~3 h no total)
    .venv/bin/python scripts/check_experiment.py $e
done
.venv/bin/python scripts/analyze.py              # report/tab/ e report/fig/
cd report && latexmk -pdf relatorio.tex && latexmk -pdf slides.tex
```

O script de experimentos pula as combinações (instância, variante, semente) que já estão no CSV, então pode ser
interrompido e retomado. A variável `MAX_EVALS` muda o orçamento (padrão 80 000).

## Estrutura

```
src/        código C++ (leitura, solução/verificador, decodificadores, BL, BRKGA, guloso, CLI)
tests/      testes de unidade (framework mínimo próprio, sem dependências)
scripts/    download, conversão de referência, experimentos e análise
data/       instâncias da OR-Library e reference.csv
results/    CSVs brutos dos experimentos, logs de convergência e ambiente.txt
tuning/     decisões da calibração
report/     relatório (modelo SBC), slides, tabelas (tab/) e figuras (fig/)
```
