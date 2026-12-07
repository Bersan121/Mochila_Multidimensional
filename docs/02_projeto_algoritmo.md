# 02 — Projeto do algoritmo: BRKGA para o MKP

Este documento fixa **o que** implementar e **por quê**. Não precisa seguir Chu & Beasley à risca: o método exigido é o AG com chaves aleatórias. As escolhas abaixo visam (a) corretude simples de verificar, (b) bom desempenho contra a referência e (c) componentes que possam ser ligados e desligados para a análise de ablação.

## 1. Visão geral

BRKGA (Gonçalves & Resende, 2011), com estas peças:

1. **Cromossomo**: vetor de `n` chaves reais em [0, 1), uma por item.
2. **Decodificador guloso**: transforma as chaves numa ordem de prioridade dos itens e insere cada item se ele couber. A solução gerada é **sempre viável e maximal**, então não há penalidade nem reparo de inviabilidade.
3. **Busca local** (opcional por *flag*): melhora a solução decodificada com trocas 1-1 e reinserção.
4. **Ajuste lamarckiano** (opcional): reescreve as chaves do cromossomo para que codifiquem a solução melhorada.
5. **População inicial semeada** (opcional): parte dos indivíduos codifica a ordem gulosa por eficiência.
6. **Reinício** (opcional): mantém a elite e regenera o resto quando a busca estagna.

O problema-específico fica todo no decodificador. O núcleo do BRKGA (populações, cruzamento enviesado, mutantes) é genérico.

## 2. Representação e avaliação

- **Instância**: `n`, `m`, `p[n]`, `w[m][n]` (guardar também transposta `wT[n][m]` para acesso contíguo por item), `b[m]`.
- **Solução**: `x` (vetor de bytes ou bitset), `load[m]` (consumo acumulado), `profit`.
- **Função objetivo**: `f(x) = Σ p_j x_j`. Como o decodificador só gera soluções viáveis, a aptidão é o próprio lucro.
- **Desempate** (opcional): entre lucros iguais, prefira a solução com maior folga normalizada `Σ_i (b_i − load_i)/b_i`. Isso favorece soluções com mais espaço para a busca local.
- **Tolerância nas restrições**: o teste de capacidade usa `load_i ≤ b_i + 10⁻⁹·max(1, b_i)`. Nas instâncias `mknapcb` os dados são inteiros e as somas em `double` são exatas, então a tolerância não tem efeito; ela só evita falsos inviáveis por arredondamento nos valores fracionários do `mknap1`.
- **Verificador independente**: função `is_feasible(x)` que recalcula tudo do zero, em O(nm). Use-o nos testes e **valide a melhor solução de toda execução** antes de gravá-la.

## 3. Medida de eficiência dos itens

Usada no decodificador enviesado, na semeadura e na busca local:

```
e_j = p_j / Σ_i (λ_i · w_ij)
```

Opções para os pesos `λ_i` (escolher uma e justificar):

- **λ_i = 1 / b_i** (normalização pela capacidade): simples, sem dependências. **Padrão.**
- **λ_i = d_i / b_i**, com `d_i = Σ_j w_ij / b_i` (demanda relativa): dá mais peso às restrições mais apertadas.
- **λ_i = duais da relaxação LP**: é o que Chu & Beasley usam (*pseudo-utility*). É a melhor opção, mas exige resolver o LP. Pode ser feito fora do C++ por um script Python (`scipy.optimize.linprog`, método HiGHS) que grava `duals/<instancia>.txt`, lido pelo C++ se existir. Fica como **extensão opcional**. Se fizer, os valores LP calculados devem bater com os de `mkcbres`, o que serve de teste.

## 4. Decodificadores

Seja `k` o cromossomo.

**D1 — prioridade pura**: ordena os itens por `k_j` decrescente. Para cada item na ordem, insere se `load_i + w_ij ≤ b_i` para todo `i`. Custo: O(n log n + n·m).
O resultado é maximal: um item recusado não volta a caber, porque a carga só cresce.

**D2 — prioridade enviesada por eficiência (padrão)**: ordena por `score_j = k_j · ê_j^β`, onde `ê_j = e_j / max(e)` e `β ≥ 0` é parâmetro (β = 0 recupera D1). Com β > 0 as chaves ajustam a ordem gulosa por eficiência em vez de começar do zero. Isso acelera bastante a convergência.

Recomendação de implementação: pré-calcular `ê_j^β` uma vez por instância e usar `std::sort` sobre índices. Para n = 500, um `partial_sort` não compensa, porque o decodificador percorre quase todos os itens.

## 5. Busca local (BL)

Aplicada sobre a solução decodificada, com primeira melhora:

1. **ADD**: tenta inserir qualquer item fora da solução que caiba. Depois de D1/D2 isso só acontece após uma remoção.
2. **SWAP 1-1**: para `i` dentro e `j` fora com `p_j > p_i`, troca se `load − w_·i + w_·j ≤ b`. Ao aceitar, roda ADD de novo.
3. (Opcional) **SWAP 2-1**: remove dois itens e insere um de lucro maior. É mais caro; só use se o tempo permitir.

Teste cada movimento em O(m) com o vetor `load`. Para limitar o custo (pior caso O(n²·m) por passada):

- percorra os itens de fora em ordem decrescente de `e_j` e os de dentro em ordem crescente de `e_j`;
- limite o número de passadas, ou aplique a BL só: (a) ao melhor indivíduo de cada geração, ou (b) a cada filho com probabilidade `p_ls`.

A escolha (a)/(b) e `p_ls` são parâmetros de calibração. Recomendação inicial: (b) com `p_ls = 0,1`, mais BL completa sempre no melhor indivíduo quando ele mudar.

## 6. Ajuste lamarckiano das chaves

Depois da BL, a solução `x'` pode não ser a que as chaves codificam. Para manter a consistência genótipo–fenótipo:

- itens com `x'_j = 1` recebem chaves no intervalo superior e itens com `x'_j = 0`, no inferior, preservando a ordem relativa original dentro de cada grupo. Exemplo: para D1, `k_j ← 0,5 + 0,5·k_j` se escolhido e `k_j ← 0,5·k_j` se não. Para D2, o mapeamento tem de considerar `ê_j^β`. Procedimento (vale também para D1, em que `ê_j^β = 1`):
  1. monte a ordem-alvo: primeiro os itens com `x'_j = 1`, depois os com `x'_j = 0`, cada grupo em ordem decrescente do score original;
  2. atribua scores-alvo decrescentes por posição, `s_j = (n − pos_j) / n`;
  3. calcule `k_j = s_j / ê_j^β`;
  4. **renormalize**: divida todas as chaves por `max_j k_j · (1 + ε)` (ex.: ε = 10⁻⁹). Sem isso, itens de eficiência baixa recebem chave ≥ 1, fora de [0, 1). Como a divisão é pela mesma constante, a ordem dos scores não muda.
- Verifique em teste unitário que decodificar o cromossomo ajustado reproduz `x'`. Isso só é garantido porque a BL **termina com ADD**, ou seja, `x'` é maximal: os itens escolhidos vêm primeiro e todos cabem (`x'` é viável); depois nenhum item de fora cabe. O teste deve deixar essa condição explícita (por exemplo, checando que `x'` é maximal antes do ajuste).

É um componente de ablação: compare com e sem ajuste.

## 7. Núcleo do BRKGA

População de tamanho `P`, dividida a cada geração em:

- **Elite** (`P_e = ⌈pe·P⌉` melhores): copiados para a próxima geração.
- **Mutantes** (`P_m = ⌈pm·P⌉`): cromossomos novos, totalmente aleatórios.
- **Filhos** (`P − P_e − P_m`): cruzamento uniforme enviesado entre um pai **elite** e um pai **não elite**, ambos sorteados uniformemente. Cada gene vem do pai elite com probabilidade `ρ_e`.

Em pseudo-fluxo:

```
inicializa população (aleatória + sementes)
decodifica todos
enquanto não atingir o critério de parada:
    ordena por aptidão
    nova pop = elite ∪ mutantes ∪ filhos(elite × não-elite, ρe)
    decodifica (+ BL + ajuste) os novos indivíduos
    atualiza melhor global, registra convergência
    se sem melhora há R gerações: reinicia (mantém elite, regenera o resto)
```

**Controle de duplicatas** (opcional, boa prática herdada de Chu & Beasley): guarde um hash da solução decodificada (ex.: hash do bitset) e, se um filho duplicar alguém da população, troque-o por um mutante. Isso mantém a diversidade.

**Populações independentes** (opcional): `K` populações com troca dos `T` melhores a cada `G_ex` gerações. Só implemente se sobrar tempo.

## 8. População inicial (semeadura)

- 1 indivíduo cujas chaves codificam a ordem gulosa por eficiência (`k_j = ê_j` normalizado por posto). Com D2 (β > 0), chaves constantes já reproduzem o guloso; use `k_j = 1 − 2⁻⁵³` (o maior `double` abaixo de 1) para todos, e não `k_j = 1`, porque as chaves vivem em [0, 1). Com D1 (β = 0), chaves constantes dariam a ordem dos índices, então use `k_j = ê_j` normalizado por posto.
- Alguns indivíduos (ex.: 5% de `P`) com chaves gulosas perturbadas por ruído pequeno (ex.: ±0,05).
- O restante, aleatório.

Esse é outro componente de ablação.

## 9. Critério de parada

Para comparar de forma justa e reprodutível, a parada principal é por **número de avaliações** (chamadas ao decodificador), com limite de tempo como salvaguarda:

- `max_evals`: ex.: 200 000 a 1 000 000. Chu & Beasley geravam 10⁶ filhos não duplicados.
- `time_limit` (segundos): salvaguarda. O tempo gasto é registrado sempre.
- Opcional: parar se atingir o valor LP arredondado para baixo, que prova otimalidade.

Defina o orçamento depois de medir o custo de uma avaliação em n = 500, m = 30 e de fazer a conta da seção 5 de `03_plano_experimentos.md`.

## 10. Parâmetros (valores iniciais a calibrar)

| Parâmetro | Símbolo | Inicial | Faixa para calibração | Justificativa |
|---|---|---|---|---|
| Tamanho da população | P | 200 | {100, 200, 400} | Gonçalves & Resende sugerem P proporcional a n; limitamos pelo orçamento |
| Fração elite | pe | 0,20 | {0,10; 0,15; 0,20; 0,25} | Faixa recomendada 0,10–0,25 |
| Fração mutantes | pm | 0,15 | {0,05; 0,10; 0,15; 0,20} | Faixa recomendada 0,10–0,30 |
| Prob. herdar da elite | ρe | 0,70 | {0,60; 0,70; 0,80} | Faixa recomendada 0,50–0,80 |
| Viés de eficiência | β | 1,0 | {0; 0,5; 1; 2} | β = 0 é a prioridade pura (D1) |
| Prob. de busca local | p_ls | 0,10 | {0; 0,05; 0,1; 0,3} | Equilibra custo e ganho |
| Gerações para reinício | R | 200 | {100, 200, ∞} | Escapar de estagnação |
| Orçamento | max_evals | a definir | fixo | Igual para todas as variantes |

Os valores finais e a justificativa (resultado da calibração) vão para o relatório.

## 11. Gerador de números aleatórios e reprodutibilidade

- Use **`std::mt19937_64`** (Mersenne Twister, exigido), semeado pela linha de comando com `--seed`.
- **Não** use `std::uniform_real_distribution` nem `std::generate_canonical` para gerar as chaves: a saída depende da implementação da biblioteca padrão. Converta à mão: `chave = (rng() >> 11) * 0x1.0p-53`, em [0, 1). Para inteiros num intervalo, use um método determinístico próprio (ex.: Lemire ou rejeição simples).
- Uma única instância do gerador por execução, passada por referência. Com a mesma semente, a mesma instância e o mesmo binário, o resultado tem de ser idêntico. Isso deve ser testado.

## 12. Organização do código (sugestão)

```
CMakeLists.txt (ou Makefile)       -O3 -march=native, C++17
src/
  instance.hpp/.cpp     leitura OR-Library (por tokens, double), mkcbres
  solution.hpp/.cpp     estrutura de solução, avaliação, verificador
  rng.hpp               wrapper mt19937_64 + conversões determinísticas
  decoder.hpp/.cpp      D1/D2, eficiência
  local_search.hpp/.cpp ADD, SWAP 1-1 (2-1 opcional)
  brkga.hpp/.cpp        núcleo genérico, parâmetros, reinício, duplicatas
  greedy.hpp/.cpp       baseline guloso determinístico
  main.cpp              CLI, log CSV
tests/                  testes de unidade (mknap1, decodificador, ajuste, reprodutibilidade)
scripts/
  download_instances.sh
  parse_mkcbres.py      -> data/reference.csv
  run_experiments.sh    execução sequencial com retomada
  analyze.py            pandas/scipy/matplotlib -> tabelas e figuras
data/                   instâncias da OR-Library e reference.csv (versionadas, ~5 MB, para a reprodução não depender do servidor; o script também baixa)
results/                CSVs brutos
report/                 relatório e figuras
```

### Interface de linha de comando

```
./mkp_brkga --file data/mknapcb1.txt --index 0 --seed 1 \
            --P 200 --pe 0.2 --pm 0.15 --rhoe 0.7 --beta 1 --pls 0.1 \
            --restart 200 --max-evals 500000 --time-limit 60 \
            --variant full --conv-log results/conv/<id>.csv
```

Saída: **uma linha CSV** no stdout:
`instancia,m,n,alpha,idx,variant,seed,best,evals_to_best,time_to_best,total_time,total_evals,generations,feasible`
mais, opcionalmente, o log de convergência (`geração,evals,tempo,melhor,média_elite`).

### Decisões de implementação (registradas na etapa 03)

- **Avaliação** = uma chamada ao decodificador. A busca local e o ajuste lamarckiano não contam como avaliação; o custo deles aparece no tempo, sempre registrado.
- **Duplicatas**: o filho cujo hash de solução já existe na nova população é trocado por um mutante, e essa nova decodificação conta como avaliação.
- **Fim do orçamento**: a execução para exatamente em `max_evals`, mesmo no meio de uma geração; o melhor global já está registrado.
- **Coluna `alpha`** do CSV: média sobre os recursos de `b_i / Σ_j w_ij`, arredondada a 2 casas; nos `mknapcb` dá exatamente 0,25, 0,50 ou 0,75.

## 13. Variantes para comparação (ablação)

| ID | Descrição |
|---|---|
| `greedy` | Guloso determinístico por eficiência (+ ADD). Baseline trivial, sem semente. |
| `greedy_ls` | Guloso + busca local. Mostra quanto vem só da BL. |
| `rk_pure` | BRKGA com D1, sem semeadura, BL, ajuste ou reinício. É o AG de chaves aleatórias "de livro". |
| `rk_bias` | `rk_pure` + D2 (β calibrado) |
| `rk_seed` | `rk_bias` + semeadura |
| `rk_ls` | `rk_seed` + busca local |
| `full` | `rk_ls` + ajuste lamarckiano + reinício + controle de duplicatas |

Todas as variantes estocásticas usam o mesmo orçamento `max_evals` e as mesmas sementes. A variante `full` é a proposta final do grupo.
