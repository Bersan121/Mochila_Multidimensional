# 01 — Problema, aplicação e instâncias

> DCC136 – Inteligência Computacional (UFJF, 2026.3). Trabalho final: entrega em 07/12/2026.
> Metaheurística sorteada: **Algoritmo Genético com chaves aleatórias** (implementado como BRKGA, *Biased Random-Key Genetic Algorithm*).
> Linguagem: **C++** · Gerador de números aleatórios: **Mersenne Twister** (`std::mt19937_64`).

## 1. Definição do problema

**Problema da Mochila Multidimensional** (*Multidimensional Knapsack Problem*, MKP).

Dados `n` itens e `m` recursos (dimensões):

- `p_j > 0`: lucro do item `j`;
- `w_ij ≥ 0`: consumo do recurso `i` pelo item `j`;
- `b_i > 0`: capacidade do recurso `i`.

Modelo de programação inteira:

```
max   Σ_j p_j x_j
s.a.  Σ_j w_ij x_j ≤ b_i      i = 1..m
      x_j ∈ {0,1}             j = 1..n
```

Características relevantes para a resolução:

- É NP-difícil no sentido forte para `m` variável. Para `m = 1` vira a mochila 0-1 clássica, que tem algoritmo pseudopolinomial.
- O espaço de busca tem `2^n` soluções. Com `n = 500`, enumerar está fora de questão.
- A viabilidade de uma solução se verifica em O(n·m). Uma alteração de um bit se avalia em O(m) mantendo o vetor de consumo acumulado.
- A **relaxação linear** (troca `x_j ∈ {0,1}` por `0 ≤ x_j ≤ 1`) dá um limite superior bom e barato. Chu & Beasley usam esse limite para medir qualidade (gap LP).
- Quanto menor a folga das restrições (*tightness ratio* α pequeno), menos itens cabem e mais difícil costuma ser o problema em termos de gap relativo.
- Quanto maior `m`, mais difícil: o gap médio da literatura cresce com `m` (ver tabela na seção 5).

### Exemplo ilustrativo (para o relatório/slides)

5 itens, 2 recursos (CPU, RAM):

| Item | Lucro | CPU | RAM |
|---|---|---|---|
| A | 10 | 4 | 2 |
| B | 7  | 2 | 3 |
| C | 8  | 3 | 3 |
| D | 4  | 1 | 2 |
| E | 6  | 3 | 1 |

Capacidades: CPU ≤ 7, RAM ≤ 6.

- {A, B}: lucro 17, CPU 6, RAM 5 → viável.
- {A, C}: lucro 18, CPU 7, RAM 5 → viável.
- {A, B, D}: lucro 21, CPU 7, RAM 7 → **inviável** (estoura RAM).
- {B, C, D}: lucro 19, CPU 6, RAM 8 → **inviável**.
- {A, E}: lucro 16, CPU 7, RAM 3 → viável.
- {B, D, E}: lucro 17, CPU 6, RAM 6 → viável.
- {C, D, E}: lucro 18, CPU 7, RAM 6 → viável.

Ótimo: **18** ({A, C} ou {C, D, E}). O guloso por eficiência `e_j = p_j / Σ_i (w_ij / b_i)` ordena A (11,1), E (10,1), B (8,9), C (8,6), D (8,4). Ele pega A e depois E, esgota a CPU e para em **16**. O exemplo mostra que uma heurística gulosa razoável fica longe do ótimo, o que motiva a metaheurística. (Antes de pôr o exemplo no relatório, confira-o por enumeração com o próprio código.)

## 2. Aplicação prática

- **Computação em nuvem**: escolher quais VMs ou contêineres admitir num servidor físico. Cada aplicação consome CPU, RAM, disco e banda ao mesmo tempo, e o objetivo é maximizar receita ou prioridade sem estourar nenhuma cota. Cada recurso é uma dimensão da mochila.
- **Seleção de portfólio de projetos**: escolher projetos de investimento com orçamentos por período ou por categoria. O conjunto `mknap1` (Petersen, 1967) vem exatamente de seleção de projetos de P&D.
- Outras: alocação de processadores e bases de dados em sistemas distribuídos, carregamento de carga, corte de estoque.

## 3. Instâncias

Fonte: OR-Library, J. E. Beasley — <http://people.brunel.ac.uk/~mastjjb/jeb/orlib/mknapinfo.html>
Arquivos: `http://people.brunel.ac.uk/~mastjjb/jeb/orlib/files/<nome>.txt`

| Arquivo | Uso no trabalho | Conteúdo |
|---|---|---|
| `mknap1.txt` | **Validação de corretude** | 7 instâncias pequenas (n de 6 a 50) com ótimo conhecido. Os valores podem ser **fracionários** (ex.: 8706.1). |
| `mknapcb1.txt` … `mknapcb9.txt` | **Experimentos principais** | 9 × 30 = 270 instâncias de Chu & Beasley |
| `mkcbres.txt` | **Comparador** | Melhor solução de Chu & Beasley (BKS-CB) e valor da relaxação LP para as 270 instâncias |
| `mknap2.txt` | Opcional | 48 instâncias da literatura em formato próprio (descrito no arquivo); não é necessário |

### Mapeamento dos arquivos Chu & Beasley

| Arquivo | m | n | Nomes em `mkcbres` |
|---|---|---|---|
| mknapcb1 | 5  | 100 | `5.100-00` … `5.100-29` |
| mknapcb2 | 5  | 250 | `5.250-xx` |
| mknapcb3 | 5  | 500 | `5.500-xx` |
| mknapcb4 | 10 | 100 | `10.100-xx` |
| mknapcb5 | 10 | 250 | `10.250-xx` |
| mknapcb6 | 10 | 500 | `10.500-xx` |
| mknapcb7 | 30 | 100 | `30.100-xx` |
| mknapcb8 | 30 | 250 | `30.250-xx` |
| mknapcb9 | 30 | 500 | `30.500-xx` |

Em cada arquivo: problemas 00–09 têm α = 0,25; 10–19 têm α = 0,50; 20–29 têm α = 0,75.
Geração (Chu & Beasley): `w_ij` inteiro uniforme em [0, 1000]; `b_i = α · Σ_j w_ij`; `p_j = Σ_i w_ij / m + 500·q_j`, com `q_j` uniforme em (0, 1). Isso cria correlação entre lucro e peso, que é o que torna as instâncias difíceis.

O mapeamento acima vem de `mknapcb1 = 5.100` (verificado em `mkcbres`). **Confirme os demais no parser** checando `n` e `m` lidos de cada arquivo.

### Formato (mknap1 e mknapcb*)

Os números aparecem separados por espaços e quebras de linha arbitrárias. Leia por *tokens*, nunca por linhas.

```
K                                  (número de problemas no arquivo)
para cada problema:
  n  m  ótimo(0 se desconhecido)
  p_1 … p_n
  w_11 … w_1n
  …
  w_m1 … w_mn
  b_1 … b_m
```

### Formato de `mkcbres.txt`

Texto livre no início, depois duas tabelas: "Best Feasible Solution Value" (linhas `5.100-00   24381`) e "LP optimal" (linhas `5.100-00   2.4585902722e+04`). Extraia com uma expressão regular `^(\d+)\.(\d+)-(\d+)\s+(\S+)$`, alternando de tabela quando aparecer o cabeçalho "LP optimal".

**Adaptações necessárias:** nenhuma nas instâncias. Só é preciso (i) usar `double` no parser por causa de `mknap1` e (ii) converter `mkcbres` para CSV (`instancia,file,m,n,alpha,idx,bks_cb,lp`). A coluna `file` é o arquivo `mknapcbK` que contém a instância, e `idx` é a posição dela dentro desse arquivo; juntos, dão os argumentos `--file data/<file>.txt --index <idx>` da CLI.

## 4. Métricas de qualidade usadas pela literatura

- **Gap LP** (métrica de Chu & Beasley): `gap_LP = 100 · (LP − z) / LP`. É sempre ≥ 0 e não depende de BKS que mudam com o tempo.
- **Gap para a BKS de Chu & Beasley**: `gap_BKS = 100 · (BKS_CB − z) / BKS_CB`. Valor negativo significa que superamos a solução do artigo base.
- Os BKS em `mkcbres` são de 1998. Trabalhos posteriores (Vasquez & Hao 2001; Boussier et al. 2010, que provaram ótimos para as instâncias 5×*) melhoraram muitos valores. **Use CB como comparador principal** porque é a referência indicada no trabalho; cite que existem valores melhores.

## 5. Tabela de referência: gap LP médio de Chu & Beasley

Calculada a partir de `mkcbres.txt` (BKS-CB vs. LP), média de 10 instâncias por célula. Bate com a média geral de 0,54% relatada no artigo.

| m × n | α = 0,25 | α = 0,50 | α = 0,75 | Média |
|---|---|---|---|---|
| 5 × 100  | 0,989 | 0,451 | 0,318 | 0,586 |
| 5 × 250  | 0,227 | 0,116 | 0,079 | 0,141 |
| 5 × 500  | 0,084 | 0,042 | 0,026 | 0,051 |
| 10 × 100 | 1,562 | 0,795 | 0,482 | 0,946 |
| 10 × 250 | 0,500 | 0,252 | 0,152 | 0,301 |
| 10 × 500 | 0,227 | 0,105 | 0,073 | 0,135 |
| 30 × 100 | 2,914 | 1,341 | 0,829 | 1,695 |
| 30 × 250 | 1,178 | 0,519 | 0,305 | 0,667 |
| 30 × 500 | 0,612 | 0,264 | 0,166 | 0,347 |
| **Geral** |  |  |  | **0,541** |

Observação crítica para o relatório: esse é o gap da **melhor** solução do GA de CB. O artigo não dá média e desvio sobre várias sementes por instância. Portanto compare o **melhor das nossas execuções** com essa tabela e use a média e o desvio das nossas execuções como informação adicional, explicando a diferença.

## 6. Referências principais

- Chu, P. C.; Beasley, J. E. (1998). A genetic algorithm for the multidimensional knapsack problem. *Journal of Heuristics*, 4(1), 63–86.
- Bean, J. C. (1994). Genetic algorithms and random keys for sequencing and optimization. *ORSA Journal on Computing*, 6(2), 154–160.
- Gonçalves, J. F.; Resende, M. G. C. (2011). Biased random-key genetic algorithms for combinatorial optimization. *Journal of Heuristics*, 17(5), 487–525.
- Puchinger, J.; Raidl, G. R.; Pferschy, U. (2010). The multidimensional knapsack problem: structure and algorithms. *INFORMS Journal on Computing*, 22(2), 250–265.
- Vasquez, M.; Hao, J.-K. (2001). A hybrid approach for the 0-1 multidimensional knapsack problem. *IJCAI 2001*, 328–333.
- Boussier, S.; Vasquez, M.; Vimont, Y.; Hanafi, S.; Michelon, P. (2010). A multi-level search strategy for the 0–1 multidimensional knapsack problem. *Discrete Applied Mathematics*, 158(2), 97–109.
- Matsumoto, M.; Nishimura, T. (1998). Mersenne Twister: a 623-dimensionally equidistributed uniform pseudo-random number generator. *ACM TOMACS*, 8(1), 3–30.
- López-Ibáñez, M. et al. (2016). The irace package: iterated racing for automatic algorithm configuration. *Operations Research Perspectives*, 3, 43–58. (Use só se for usar o irace na calibração.)
