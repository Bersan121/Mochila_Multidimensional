# 04 — Estrutura do relatório final e da apresentação

Regras do enunciado que valem para tudo:

- **Não colocar código-fonte** no relatório nem nos slides. Use texto, fórmulas, tabelas, figuras e, no máximo, pseudocódigo de alto nível (sem sintaxe de C++).
- Incluir **link para o código-fonte** (repositório Git).
- Justificar as decisões de modelagem, implementação e configuração dos experimentos.
- A qualidade da solução não é critério de avaliação. Pesam a corretude, a qualidade dos experimentos e a **análise crítica**.
- Grupo em dupla (Gustavo Bersan e Vinícius Latini): deixe explícita a contribuição de cada integrante.

O mapa abaixo liga cada seção às etapas obrigatórias da Seção 4 do enunciado (E1–E6).

## Relatório (ABNT ou modelo SBC, 8–15 páginas)

1. **Introdução**: contexto, objetivo, metaheurística sorteada, organização do texto.
2. **O problema (MKP)**
   2.1 Formulação matemática (modelo de `01_problema_e_instancias.md`)
   2.2 Exemplo ilustrativo (5 itens, 2 recursos, com o guloso falhando)
   2.3 Características e complexidade
   2.4 Aplicações (nuvem, portfólio)
3. **Trabalhos relacionados**: Chu & Beasley (AG binário com operador de reparo DROP/ADD guiado por duais LP, população *steady-state*, 10⁶ filhos), chaves aleatórias (Bean 1994), BRKGA (Gonçalves & Resende 2011), métodos do estado da arte (Vasquez & Hao 2001; Boussier et al. 2010; revisão de Puchinger et al. 2010).
4. **Método proposto (E1, E2)**
   4.1 Representação por chaves aleatórias
   4.2 Decodificador e garantia de viabilidade (tratamento das restrições)
   4.3 Medida de eficiência dos itens
   4.4 Busca local e ajuste lamarckiano
   4.5 Núcleo BRKGA: elite, mutantes, cruzamento enviesado, reinício, duplicatas
   4.6 População inicial
   4.7 Critério de parada
   4.8 Fluxograma do algoritmo (figura) e pseudocódigo de alto nível
   4.9 Complexidade por geração
5. **Implementação**: C++17, compilador e flags, Mersenne Twister (`mt19937_64`) e como a reprodutibilidade é garantida, organização em módulos (descrição em texto, sem código), validação (testes em `mknap1` e verificador independente), link do repositório.
6. **Parâmetros (E3)**: tabela final de parâmetros, método de calibração (irace ou sequencial), instâncias e sementes usadas na calibração, figuras de sensibilidade e justificativa de cada valor.
7. **Experimentos (E4)**: instâncias (tabela m×n×α, origem, formato), sementes, número de execuções, orçamento, máquina, variantes comparadas.
8. **Resultados e discussão (E5)**
   8.1 Validação em `mknap1`
   8.2 Comparação com Chu & Beasley (tabela-mãe + teste estatístico)
   8.3 Ablação (boxplot, Friedman/Nemenyi, Wilcoxon)
   8.4 Convergência e tempo
   8.5 Influência de m, n e α
   8.6 Análise crítica, limitações e ameaças à validade
9. **Conclusão**: o que funcionou, o que não funcionou e trabalhos futuros (duais LP, SWAP 2-1, ilhas, *path relinking*).
10. **Contribuição dos integrantes**
11. **Referências**

Apêndice opcional: tabela completa por instância (270 linhas com melhor, média, desvio, BKS_CB, LP e gap).

## Apresentação (E6), 12–15 slides, ~15 min

1. Título, grupo, link do repositório
2. Problema + aplicação (nuvem)
3. Literatura: CB 1998 e BRKGA
4. Representação por chaves + decodificador (figura: chaves → ordem → mochila)
5. Busca local + ajuste lamarckiano
6. Ciclo do BRKGA (figura: elite/mutantes/cruzamento)
7. Parâmetros e calibração
8. Projeto experimental (instâncias, sementes, orçamento, variantes)
9. Resultado vs. CB (tabela-mãe resumida por m×n)
10. Ablação (boxplot + diagrama CD)
11. Convergência
12. Análise crítica e limitações
13. Conclusões e trabalhos futuros

O exemplo ilustrativo (guloso 16 vs. ótimo 18) ficou só no relatório: o grupo decidiu tirá-lo dos slides porque o
ponto já foi mostrado em sala.

O enunciado permite apresentar a partir do próprio relatório. Se faltar tempo, use as figuras do relatório nos slides.
