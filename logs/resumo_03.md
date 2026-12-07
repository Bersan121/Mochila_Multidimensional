# Resumo da etapa 03: custo por avaliação

Máquina: Intel Core i5-12450H (12 threads), 15 GB RAM, Ubuntu 24.04, g++ 13.3, `-O3 -march=native`.
Execução sequencial (uma por vez). Semente 1, `--max-evals 100000`, `--no-lp-stop`, parâmetros iniciais de `docs/02` §10
(P = 200, pe = 0,20, pm = 0,15, ρe = 0,70, β = 1, p_ls = 0,10, R = 200, BL sem limite de passadas).
Dados brutos: `logs/medicao_custo_03.csv`. Custo = `total_time / total_evals` (decodificação + BL + ajuste).

## Medição pedida (µs por avaliação)

| Instância | rk_pure | full |
|---|---|---|
| 5.100-00  | 3,8  | 7,9   |
| 30.500-00 | 29,0 | 113,5 |

## Todos os grupos (idx 00 de cada arquivo, µs por avaliação)

| Grupo | rk_pure | full |
|---|---|---|
| 5×100  | 3,8  | 7,9   |
| 5×250  | 10,9 | 29,5  |
| 5×500  | 23,1 | 91,1  |
| 10×100 | 4,0  | 8,4   |
| 10×250 | 11,3 | 31,6  |
| 10×500 | 24,8 | 95,4  |
| 30×100 | 4,7  | 8,7   |
| 30×250 | 13,0 | 36,4  |
| 30×500 | 29,0 | 113,5 |
| **Média (c)** | **13,9** | **46,9** |

Outras variantes em 30.500-00: rk_bias 28,7 µs; rk_seed 29,1 µs; rk_ls 164,2 µs (sem o ajuste lamarckiano, a BL
encontra mais trabalho a cada chamada).

Como os 9 grupos têm o mesmo número de instâncias, a média ponderada pelos grupos é a média simples das 9 linhas:
**c = 46,9 µs** (variante `full`, que é a do teste final).

## Estimativa de max_evals (docs/03, seção 5)

max_evals = ⌊10 800 / (2 700 × 46,9·10⁻⁶)⌋ = ⌊85 280⌋ → múltiplo de 10 000 abaixo: **80 000** (≥ 50 000).

## Estimativa de tempo total com max_evals = 80 000 (plano padrão)

| Experimento | Execuções | Avaliações | Custo usado | Tempo |
|---|---|---|---|---|
| Validação (mknap1) | 70 | 20 000 | < 5 µs | < 10 s |
| Calibração | ~1 080 | 40 000 | 46,9 µs | ~34 min |
| Ablação (5 estocásticas) | 675 | 80 000 | 13,9 (rk_pure, rk_bias, rk_seed), ~68 (rk_ls), 46,9 (full) | ~28 min |
| Ablação (2 gulosas) | 54 | 1 | — | segundos |
| Convergência | 36 | 80 000 | ~35 µs (média das 4 variantes) | ~2 min |
| Teste final | 2 700 | 80 000 | 46,9 µs | ~2 h 49 min |
| **Total** | | | | **~3 h 45 min** |

Fica abaixo do limite de 8 h. É uma estimativa: o custo varia com a frequência da CPU (há escalonamento de
frequência ativo) e muda se a calibração alterar P, p_ls ou o limite de passadas da BL.

## Decisão do grupo (07/12/2026)

- **max_evals = 80 000** (calibração com 40 000, metade).
- **Teste final: as 270 instâncias.**
- **Sementes do teste final: 10.** A professora sugeriu 30 sementes; o grupo manteve 10 por falta de tempo até a
  entrega. Isso deve aparecer no relatório como limitação (poder estatístico menor na variabilidade entre sementes).
