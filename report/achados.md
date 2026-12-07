# Achados (análise crítica, etapa 06)

Os números vêm de `report/tab/` (gerado por `scripts/analyze.py`). O que não é medido aparece marcado como **hipótese**.

## Teste final vs. Chu & Beasley (270 instâncias × 10 sementes, 80 000 avaliações)

- 2700 execuções, 0 inviáveis; todas as soluções passaram pelo verificador independente.
- Gap LP médio: melhor de 10 = **0,566%**, média por execução = 0,608% (dp entre sementes 0,031 p.p.), CB = **0,541%**.
- Melhor de 10 vs. BKS de CB: supera 28, iguala 122, perde 120.
- Wilcoxon pareado (gap do melhor de 10 vs. CB): p < 0,001, r = 0,77 a favor de CB, mas a mediana da diferença é 0 e a média é 0,025 p.p. A diferença é significativa, porém pequena.
- Comparação mais justa (média das execuções vs. CB): mediana da diferença 0,033 p.p., p < 0,001.
- Sem as 27 instâncias de calibração: 0,565% vs. 0,541%. Igual ao total, sem sinal de sobreajuste.

## Onde ganhamos e onde perdemos (tabela_mae)

- n = 100: praticamente empate. Iguala os 30 BKS em 5×100; 25/30 em 10×100 e em 30×100. Nenhuma vitória, 10 derrotas (gaps próximos: 0,965% vs. 0,946% e 1,705% vs. 1,695%).
- As 28 vitórias são todas em n ≥ 250, 24 delas com m ≤ 10 (5×250: 6, 5×500: 4, 10×250: 5, 10×500: 9).
- As derrotas se concentram em m = 30 (0,958% vs. 0,903%; 57 derrotas em 90). O pior grupo é 30×500 (0,424% vs. 0,347%; 27/30 derrotas).
- Por α: a diferença é maior em α = 0,25 (0,973% vs. 0,921%) e quase some em α = 0,75 (0,274% vs. 0,270%).
- **Hipótese**: com m grande, os pesos λ_i = 1/b_i representam mal a escassez real dos recursos. CB usam duais da LP. O orçamento 12,5× maior de CB também pesa.

## Ablação (27 instâncias × 5 sementes × 7 variantes)

- Friedman χ² = 146,6, p < 0,001; CD de Nemenyi = 1,73.
- Gap médio: greedy 4,007 → greedy_ls 1,577; rk_pure 1,807 → rk_bias 1,295 → rk_seed 1,039 → rk_ls 0,735 → full 0,600.
- Wilcoxon-Holm entre variantes consecutivas, todos significativos:
  - viés de eficiência: −0,512 p.p. (27/0);
  - semeadura: −0,256 p.p. (20/7, p = 0,002; o único passo que piora algumas instâncias);
  - busca local: −0,304 p.p. (27/0);
  - ajuste lamarckiano, reinício e duplicatas: −0,135 p.p. (24/0).
- O Nemenyi não separa full de rk_ls (é conservador); o Wilcoxon pareado separa.
- O BRKGA puro (rk_pure, 1,807%) não supera greedy_ls (1,577%; p = 0,162), que roda em menos de 1 ms. O desempenho vem do decodificador e da BL.
- full é mais rápido que rk_ls (3,11 s vs. 3,85 s). **Hipótese**: com o ajuste lamarckiano os filhos herdam ótimos locais e a BL tem menos trabalho.

## Convergência e custo

- No teste final, o melhor aparece em média após 35 876 das 80 000 avaliações; 20,1% das execuções melhoram no último quarto.
- Nas instâncias de convergência com n = 500, full encontra o melhor após ~79–84% do orçamento: ainda estava melhorando. **Hipótese**: mais orçamento reduziria a diferença para CB em n grande. Isso não foi testado.
- rk_pure e rk_bias estagnam nas primeiras ~10⁴ avaliações.
- Tempo médio por execução: 0,57–0,72 s (n = 100), 2,05–2,44 s (n = 250), 6,08–6,86 s (n = 500). O teste final levou 2,32 h sequenciais.

## Variabilidade

- O dp médio do gap entre sementes é 0,031 p.p.; o maior é 0,313 p.p. (30.100-07). O método é estável.

## Limitações e ameaças à validade

- 80 000 avaliações vs. 10⁶ de CB (12,5× menos), escolha imposta pelo prazo.
- 10 sementes, não as 30 sugeridas pela professora. Os testes entre instâncias (n = 270) têm poder suficiente; as estatísticas por instância são menos precisas.
- A calibração usou um fator por vez, em 27 instâncias, com 2 sementes e 40 000 avaliações, e não captura interações. O resultado sem as instâncias de calibração é igual ao total.
- Os BKS de CB são de 1998; "superar CB" não significa estar no estado da arte. O gap LP é um limite, não a distância ao ótimo.
- A máquina é diferente da de CB, então os tempos não são comparáveis.
- Pesos λ = 1/b em vez de duais LP.
- A ablação é cumulativa, e os três componentes do último passo não foram separados. O reinício não disparou na calibração (R = 200 e R = ∞ deram resultados idênticos).
