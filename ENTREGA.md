# Entrega: o que versionar e como commitar

> Gerado na etapa 09. **Nada foi commitado.** Os comandos abaixo são para vocês rodarem, na ordem.
> Repositório: <https://github.com/Bersan121/Mochila_Multidimensional>. O link aparece no relatório e nos
> slides, então ele precisa estar público, ou com acesso dado à professora, antes da entrega.

## Antes de commitar (pendências do grupo)

1. Conferir a seção **"Contribuição dos integrantes"** em `report/relatorio.tex` (divisão igualitária: Gustavo nas
   Seções 2–5; Vinícius nas Seções 6–9) e ajustar se a divisão real for outra. As notas dos slides sugerem Gustavo
   nos slides 1–6 e Vinícius nos 7–13 (`[Gustavo]` / `[Vinícius]`); o relatório não fixa quem apresenta o quê.
2. Recompilar os PDFs: `cd report && latexmk -pdf relatorio.tex slides.tex slides_notas.tex`.
3. Revisar `report/relatorio.pdf`, `report/slides.pdf` e `report/slides_notas.pdf`.

## Commits sugeridos

### 1. Documentação, enunciado e roteiro

```bash
git add .gitignore README.md especificacoes.txt "Enunciado do trabalho 2 DCC136 - 2026-3.pdf" \
        setup_env.sh docs/ prompts/ ENTREGA.md
git commit -m "Documentação do projeto, especificação do grupo e roteiro de etapas"
```

### 2. Código C++ e testes

```bash
git add CMakeLists.txt src/ tests/
git commit -m "BRKGA para a mochila multidimensional: leitura, verificador, decodificadores, busca local, núcleo e testes"
```

### 3. Scripts

```bash
git add scripts/
git commit -m "Scripts: download das instâncias, referência CB, calibração, experimentos e análise"
```

### 4. Instâncias e resultados brutos

```bash
git add data/ results/ tuning/decisions.json logs/resumo_03.md
git commit -m "Instâncias da OR-Library, referência de Chu & Beasley e resultados brutos dos experimentos"
```

`logs/resumo_03.md` (medição de custo e decisão de orçamento) é a única exceção ao `logs/*` do
`.gitignore`.

### 5. Relatório, slides, tabelas e figuras

```bash
git add report/relatorio.tex report/secao_resultados.tex report/refs.bib report/latexmkrc report/tikz/ \
        report/slides.tex report/slides_notas.tex report/slides_resultados.tex report/achados.md \
        report/tab/ report/fig/ report/template_sbc/ \
        report/relatorio.pdf report/slides.pdf report/slides_notas.pdf
git commit -m "Relatório (modelo SBC), slides, tabelas e figuras"
git push
```

## O que NÃO vai para o repositório

| Caminho | Motivo | Coberto pelo `.gitignore`? |
|---|---|---|
| `build/` | binários compilados | sim |
| `.venv/` | ambiente Python local (recriado por `./setup_env.sh`) | sim |
| `logs/*` (exceto `resumo_03.md`) | logs de execução | sim |
| `tuning/log.txt` | log da calibração (o resultado está em `results/tuning.csv` e `tuning/decisions.json`) | sim |
| `.runner/` | não usado | sim |
| `CLAUDE.md`, `CLAUDE.local.md`, `.claude/` | contexto do Claude Code | sim |
| `__pycache__/`, `*.pyc` | caches do Python | sim |
| auxiliares do LaTeX (`*.aux`, `*.log`, `*.fls`, `*.fdb_latexmk`, `*.bbl`, `*.blg`, `*.out`, `*.toc`, `*.nav`, `*.snm`, `*.vrb`, `*.synctex.gz`) | gerados na compilação | sim |

`results/conv/` (36 logs de convergência, ~150 KB) **é versionado**: o `scripts/analyze.py` precisa dele para
regenerar as figuras de convergência a partir de um clone limpo. Não são logs "em massa", só o subconjunto do
plano (índice 0 de cada arquivo, 4 variantes, semente 1).

## Arquivos grandes

Nenhum arquivo passa de 5 MB. O maior é `data/mknapcb9.txt` (1,9 MB); a pasta `data/` inteira tem ~5 MB.
Recomendação: **versionar** (decisão registrada em `docs/02` §12). O servidor da OR-Library é antigo, e as
instâncias no repositório garantem a reprodução. `scripts/download_instances.sh` continua disponível.

## Checklist da etapa 09

Verificado em 07/12/2026:

- [x] Build limpo (`cmake -S . -B <dir> -DCMAKE_BUILD_TYPE=Release && cmake --build <dir>`) sem warnings; `ctest`: 100% (unitários + reprodutibilidade da CLI).
- [x] RNG: só `std::mt19937_64` (`src/rng.hpp`); nenhuma distribuição da biblioteca padrão em `src/` ou `tests/`.
- [x] Cada módulo (`src/*.hpp`) abre com um comentário de propósito.
- [x] Contagens dos CSVs: validation 70, convergence 36, ablation 729, final 2700; todas com `feasible = 1` e `.err` vazios (`scripts/check_experiment.py`).
- [x] O hash dos fontes em `results/ambiente.txt` confere com o `src/` atual: os resultados vêm deste código.
- [x] `scripts/analyze.py` regenera todas as tabelas (`report/tab/`) e figuras (`report/fig/`), inclusive `numeros.tex`.
- [x] 10 números do relatório recalculados direto dos CSVs brutos (gap melhor/média/CB, 28/122/120, 27 derrotas em 30×500, 2,32 h, gaps da ablação, 22 510 avaliações, gaps com m = 30): todos conferem.
- [x] Relatório e slides sem código-fonte (sem listings/verbatim; só pseudocódigo em algorithm2e).
- [x] Link do repositório no README, no relatório e nos slides.
- [x] Referências: todas as citações resolvidas (sem `undefined` no log).
- [x] PDFs compilados: `relatorio.pdf` (21 páginas: ~15 de corpo + referências + apêndice por instância), `slides.pdf` (13 slides), `slides_notas.pdf`.
- [x] Seção de contribuições preenchida (divisão igualitária); **grupo**: conferir.
- [ ] **Grupo**: commitar, dar push e garantir acesso da professora ao repositório.
