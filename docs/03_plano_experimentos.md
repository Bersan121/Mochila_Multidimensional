# 03 — Plano de experimentos e análise

## 1. Perguntas que os experimentos respondem

1. **Corretude**: o código acha os ótimos conhecidos de `mknap1` e só produz soluções viáveis?
2. **Qualidade vs. literatura**: qual o gap LP do nosso BRKGA comparado ao GA de Chu & Beasley (tabela em `01_problema_e_instancias.md`, seção 5)?
3. **Contribuição de cada componente**: quanto rendem o viés de eficiência, a semeadura, a busca local e o ajuste/reinício (ablação)?
4. **Comportamento**: como a qualidade varia com `m`, `n` e α? Como é a convergência? Quanto custa em tempo?
5. **Robustez**: qual a variabilidade entre sementes?

## 2. Conjuntos de instâncias

| Conjunto | Instâncias | Uso |
|---|---|---|
| Validação | `mknap1` (7) | Teste de corretude: atingir o ótimo |
| Calibração | idx 09, 19 e 29 de cada arquivo `mknapcb` (27 instâncias, uma por grupo m×n×α) | Calibração de parâmetros |
| Ablação | idx 00, 10 e 20 de cada arquivo (27 instâncias, uma por grupo m×n×α) | Comparar variantes |
| Teste final | as 270 de `mknapcb1–9` | Resultado principal e comparação com CB |

Calibrar num subconjunto e avaliar em todas traz um risco de sobreajuste pequeno (27 de 270). Diga isso no relatório. Se quiser eliminá-lo por completo, reporte também a média do teste excluindo as 27 instâncias de calibração.

## 3. Sementes

- **10 execuções independentes por instância e configuração**, com as sementes fixas `1, 2, …, 10`. As mesmas sementes valem para todas as variantes (comparação pareada).
- Para a calibração, use 2 sementes (`101, 102`), diferentes das do teste.
- Na ablação, use as sementes `1–5` (ver seção 5).

## 4. Calibração de parâmetros

Duas opções. Escolha uma e documente.

**A) irace** (se o R estiver disponível): faixas da tabela da seção 10 de `02_projeto_algoritmo.md`, orçamento de ~2000 execuções, instâncias de calibração, objetivo = gap LP. É a mais defensável na banca.

**B) Calibração sequencial um-fator-por-vez** (rápida, cabe no prazo):
1. Fixe os valores iniciais.
2. Varie `β` ∈ {0; 0,5; 1; 2} e fique com o melhor gap LP médio.
3. Com β fixo, varie `P` ∈ {100, 200, 400}.
4. Depois `(pe, pm)` em grade 3×3 reduzida: pe ∈ {0,10; 0,20; 0,25}, pm ∈ {0,05; 0,15; 0,20}.
5. Depois `ρe` ∈ {0,6; 0,7; 0,8}, depois `p_ls` ∈ {0; 0,05; 0,1; 0,3}, depois `R`.
6. **Regra de escolha** (decisão do grupo, 07/12/2026): em cada passo, o valor de menor gap LP médio só substitui o valor inicial (recomendado pela literatura) se o teste de Wilcoxon pareado sobre os gaps médios por instância (27 pares) der p < 0,05. Caso contrário, é empate e fica o valor inicial. A regra original (diferença menor que o desvio-padrão entre sementes = empate) ignorava o pareamento por instância e mantinha valores claramente piores; o desvio entre sementes continua registrado como informação.

Gere uma tabela e um gráfico (gap médio por valor do parâmetro) para justificar cada escolha no relatório.

## 5. Orçamento computacional (execução sequencial)

**Decisão do grupo: os experimentos rodam sequencialmente, uma execução por vez, sem paralelismo.** Assim o tempo de relógio é igual à soma dos tempos de CPU, e o orçamento tem de ser dimensionado para caber no prazo.

Antes de fixar `max_evals`, meça na etapa 03 o custo médio de uma avaliação (decodificação + BL) em `30.500` (o grupo mais caro) e em `5.100`. Use a média ponderada pelos grupos como `c` (em segundos).

```
tempo_total ≈ Σ_experimentos (#instâncias × #variantes × #sementes × max_evals × c)
```

**Plano padrão (meta: ~6 h de relógio no total)**

| Experimento | Instâncias | Variantes | Sementes | Avaliações | Execuções |
|---|---|---|---|---|---|
| Validação | 7 (`mknap1`) | `full` | 10 | `max_evals` (80 000) | 70 (segundos) |
| Calibração | 27 (idx 09, 19, 29) | ~20 configs | 2 | `max_evals/2` | ~1 080 |
| Ablação | 27 (idx 00, 10, 20 de cada arquivo) | 5 estocásticas + 2 gulosas | 5 | `max_evals` | 675 + 54 |
| Convergência | 9 (idx 00) | 4 | 1 | `max_evals` | 36 |
| Teste final | 270 | `full` | 10 | `max_evals` | 2 700 |

`max_evals` é escolhido para que o **teste final caiba em ~3 h**:

```
max_evals = ⌊ 10 800 s / (2 700 × c) ⌋, arredondado para baixo a um múltiplo de 10 000, no mínimo 50 000
```

Exemplo: com `c = 40 µs`, `max_evals = 100 000`, 4 s por execução, 3 h no teste final, ~45 min na ablação e ~1 h na calibração.

Isso dá **um orçamento 10 vezes menor que o de Chu & Beasley** (10⁶ filhos). Diga isso no relatório como limitação e use-o na discussão: se mesmo assim chegarmos perto de CB, isso fala a favor do método; se ficarmos atrás, o orçamento é uma explicação candidata (as curvas de convergência mostram se a busca ainda estava melhorando no fim).

Validação com o mesmo orçamento do teste final (mudança de 07/12/2026): com os parâmetros calibrados (pm = 0,05), a semente 8 de `mknap1-5` só atinge o ótimo na avaliação 22 510, acima das 20 000 originalmente previstas. A validação deve usar a mesma configuração do teste final, e o custo extra é de segundos.

Se a estimativa total passar de 8 h, nesta ordem: reduza as sementes do teste final para 5, depois a ablação para 3 sementes, depois `max_evals`. Nunca corte a validação.

Os scripts de execução devem ter **retomada**: antes de cada execução, verificar se a linha `(instância, variante, semente)` já está no CSV e pulá-la. Se a máquina cair, nada se perde. Rode dentro do `tmux` e anote no relatório CPU, RAM, sistema, compilador e flags.

## 6. Dados registrados

Por execução, uma linha em `results/<experimento>.csv`:
`instancia,m,n,alpha,idx,variant,seed,best,evals_to_best,time_to_best,total_time,total_evals,generations,feasible`

Log de convergência (`geração,evals,tempo,melhor,média_elite`) só para um subconjunto representativo, para não gerar arquivos demais: idx 00 de cada arquivo, semente 1, todas as variantes.

## 7. Métricas

Por execução: `gap_LP = 100·(LP − best)/LP` e `gap_BKS = 100·(BKS_CB − best)/BKS_CB`.

Por instância (sobre as sementes): melhor, média, desvio-padrão, pior, **taxa de acerto** (% de execuções com `best ≥ BKS_CB`), tempo médio e tempo médio até a melhor.

Por grupo (m×n×α, depois m×n, depois geral): média das métricas acima.

Indicadores-chave do relatório:

1. **Gap LP do melhor de 10** por grupo, ao lado da tabela de CB. É a comparação direta com a literatura.
2. **Gap LP médio** (média das 10 execuções) por grupo. Mostra a robustez.
3. **Nº de instâncias em que igualamos, superamos ou ficamos abaixo de BKS_CB.**
4. Tempo médio por grupo. CB rodaram em Silicon Graphics Indigo de 1998; diga explicitamente que tempos não são comparáveis e use avaliações como medida de esforço.

## 8. Análise estatística

- **Variantes (ablação)**: para cada par de interesse (`rk_pure`→`rk_bias`→`rk_seed`→`rk_ls`→`full`), teste de **Wilcoxon pareado** sobre o gap LP médio por instância (n = 27), α = 0,05, com correção de Holm para as comparações múltiplas. Para todas as variantes juntas, teste de **Friedman** + pós-teste de Nemenyi com diagrama de diferença crítica.
- **Contra CB**: Wilcoxon pareado entre `gap_LP(melhor de 10)` e `gap_LP(CB)` nas 270 instâncias. Reporte também a mediana das diferenças.
- Efeito de m, n e α: tabelas cruzadas e gráfico de linhas do gap vs. n, uma linha por m, painéis por α.

## 9. Figuras sugeridas (para o relatório e slides)

1. Tabela-mãe: gap LP (nosso melhor, nossa média ± desvio, CB) por m×n×α.
2. Boxplot do gap LP por variante (ablação).
3. Diagrama de diferença crítica (Friedman/Nemenyi).
4. Curvas de convergência (melhor e média da elite vs. avaliações) de uma instância de cada m, comparando `rk_pure` e `full`.
5. Gap vs. n, por m e α.
6. Tempo médio por grupo (barras, escala log se preciso).
7. Calibração: gap médio vs. valor de cada parâmetro.

## 10. Análise crítica: pontos que o relatório deve discutir

- Onde ficamos pior que CB e por quê (provavelmente em m = 30 e α = 0,25, onde CB também tem os maiores gaps). Relacione com a qualidade da medida de eficiência: CB usam duais LP, nós usamos `1/b_i`.
- O custo da busca local versus o número de gerações que ela tira do orçamento.
- Variabilidade entre sementes: instâncias com desvio alto indicam paisagem difícil ou convergência prematura.
- Limitações: orçamento menor que o de CB (se for o caso), calibração num subconjunto, máquina diferente.
- Ameaças à validade: BKS_CB são de 1998 e há valores melhores na literatura; o gap LP é só um limite e não o ótimo.
