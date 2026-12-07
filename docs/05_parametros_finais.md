# 05 — Parâmetros finais (resultado da calibração)

> Gerado na etapa 04 a partir de `results/tuning.csv` e `tuning/decisions.json` (log em `tuning/log.txt`).
> Os valores abaixo são os padrões de `BrkgaParams` (`src/brkga.hpp`) e, portanto, da variante `full`.
> As demais variantes (`rk_pure` … `rk_ls`) partem dos mesmos valores e só desligam componentes.

## Tabela final

| Parâmetro | Símbolo | Inicial (`docs/02` §10) | **Final** | Gap LP médio do final (%) |
|---|---|---|---|---|
| Tamanho da população | P | 200 | **200** | 0,6227 |
| Fração elite | pe | 0,20 | **0,20** | 0,6227 |
| Fração de mutantes | pm | 0,15 | **0,05** | 0,6227 |
| Prob. de herdar da elite | ρe | 0,70 | **0,70** | 0,6227 |
| Viés de eficiência | β | 1,0 | **1,0** | 0,6227 |
| Prob. de busca local | p_ls | 0,10 | **0,10** | 0,6227 |
| Gerações sem melhora até reiniciar | R | 200 | **200** | 0,6227 |
| Orçamento do teste final | max_evals | a definir | **80 000** | — |

Parâmetros fixos (não calibrados): semeadura com 1 indivíduo guloso + 5% de P com ruído ±0,05; BL completa no novo
melhor global; BL probabilística até o ótimo local (sem limite de passadas); ajuste lamarckiano e controle de
duplicatas ligados; eficiência com λ_i = 1/b_i.

## Método

- **Calibração sequencial um-fator-por-vez** (opção B de `docs/03` §4): o R e o irace não estão instalados.
- Ordem: β → P → (pe, pm) em grade 3×3 → ρe → p_ls → R. Cada passo parte do melhor dos passos anteriores.
- **Instâncias**: idx 09, 19 e 29 de cada `mknapcbK` (27 instâncias, uma por grupo m×n×α), disjuntas das de ablação.
- **Sementes**: 101 e 102 (diferentes das do teste final, 1–10).
- **Orçamento por execução**: 40 000 avaliações (metade do `max_evals` do teste final).
- **Regra de escolha** (`docs/03` §4.6, decisão do grupo): o valor de menor gap LP médio substitui o inicial só se o
  Wilcoxon pareado sobre os gaps médios por instância (27 pares) der p < 0,05; senão, é empate e fica o valor inicial
  (recomendado pela literatura). O desvio-padrão entre sementes é registrado como informação.
- **Custo**: 21 configurações distintas × 54 execuções = **1 134 execuções**, **31,7 min** de relógio, sequencial.
  Todas as soluções foram aprovadas pelo verificador independente.
- Figuras: `report/fig/tuning_<param>.png` (gap LP médio ± desvio-padrão entre sementes por valor).

## Justificativa de cada valor

Gap LP médio sobre as 54 execuções de cada configuração; p = Wilcoxon pareado contra o valor escolhido.

- **β = 1,0** (D2). Os quatro valores ficaram numa faixa de 0,02 ponto percentual: β = 0 → 0,659%, 0,5 → 0,640%,
  1 → 0,650%, 2 → 0,654%. O melhor (0,5) não difere do inicial (p = 0,18), então fica β = 1, valor do projeto.
  Hipótese: no `full` o viés pesa pouco porque a semeadura e a BL já injetam a ordem gulosa; a ablação
  (`rk_pure` → `rk_bias`) mede o efeito do D2 isolado.
- **P = 200**. P = 100 → 0,636%, 200 → 0,650% (p = 0,17, empate); P = 400 → 0,672%, pior com p = 0,0495. Com
  orçamento fixo, população maior significa menos gerações; 200 é o valor inicial e segue a recomendação de
  Gonçalves & Resende de P proporcional a n, limitado pelo orçamento.
- **pe = 0,20 e pm = 0,05** (única mudança). A grade 3×3 mostrou que o efeito vem de pm: pm = 0,05 é o melhor em
  todas as três linhas de pe (0,638%, 0,623%, 0,637%), e pm = 0,20 é o pior em todas. (0,20; 0,05) teve o menor
  gap (0,623%) e é melhor que o inicial (0,20; 0,15) → 0,650%, com p = 0,0064. Também é mais barato (1,56 s contra
  1,72 s por execução); hipótese: mutantes aleatórios decodificam soluções piores, em que a BL trabalha mais. pm = 0,05 fica abaixo da faixa
  recomendada de 0,10–0,30: aqui a diversidade já vem do controle de duplicatas e do reinício. Efeito colateral:
  a convergência na validação ficou mais lenta (ver `docs/03` §5, validação com 80 000 avaliações).
- **ρe = 0,70**. 0,6 → 0,635%, 0,7 → 0,623%, 0,8 → 0,640%; o valor inicial já foi o melhor (p ≥ 0,55 contra os
  demais). Está no meio da faixa recomendada (0,50–0,80).
- **p_ls = 0,10**. É o parâmetro de maior efeito: sem BL probabilística (p_ls = 0) o gap sobe para 0,770%
  (p = 1,8·10⁻⁵); com 0,05, 0,656% (p = 0,048). p_ls = 0,30 teve gap um pouco menor (0,609%), mas sem diferença
  significativa (p = 0,14) e com 2,2× o tempo (3,37 s contra 1,56 s por execução). Fica 0,10: mesmo resultado
  estatístico pela metade do custo.
- **R = 200**. R = 100 → 0,629% (p = 0,40); R = 200 e R = ∞ deram resultados **idênticos** (0,6227%): com 40 000
  avaliações (~235 gerações) o reinício nunca chegou a disparar com R = 200. A escolha segue o valor inicial; a
  calibração não distingue R = 200 de R = ∞ neste orçamento. No teste final (80 000 avaliações, ~470 gerações) o
  reinício pode disparar; a ablação (`rk_ls` → `full`) mede o efeito conjunto de ajuste, reinício e duplicatas.

## Orçamento

**max_evals = 80 000** por execução (decisão do grupo, `logs/resumo_03.md`), com 10 sementes e as 270 instâncias
no teste final. Pela fórmula de `docs/03` §5 com o custo da etapa 03 (c = 46,9 µs) dá 80 000; a professora
sugeriu 30 sementes e o grupo manteve 10 pelo prazo (limitação a citar no relatório). É um orçamento 12,5× menor
que o de Chu & Beasley (10⁶ filhos).

## Limitações da calibração

- Um fator por vez não captura interações (exceto pe × pm, calibrados em grade).
- 2 sementes e 27 instâncias: poder estatístico modesto; vários "empates" podem esconder diferenças pequenas.
- Calibrado em 27 das 270 instâncias do teste final; para afastar sobreajuste, a análise reporta também a média do
  teste sem essas 27.
- Orçamento da calibração (40 000) é metade do teste final; o melhor valor pode mudar com mais avaliações
  (em especial R e pm).
