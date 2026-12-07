#!/usr/bin/env bash
# Cria e verifica o ambiente do projeto.
#   ./setup_env.sh          cria a .venv (cmake + bibliotecas Python) e verifica tudo
#   ./setup_env.sh --check  só verifica, sem instalar nada
# Variável opcional: PYTHON=/caminho/python3 (padrão: python3)
set -uo pipefail
cd "$(dirname "$0")"

PY_PKGS="pandas scipy matplotlib scikit-posthocs cmake"

check() {
  local ok=1
  if command -v g++ >/dev/null; then echo "[ok]    g++ $(g++ -dumpversion)"
  else echo "[falta] g++ (sudo apt install build-essential)"; ok=0; fi

  if [ -x .venv/bin/python ]; then
    if .venv/bin/python -c "import pandas, scipy, matplotlib, scikit_posthocs" 2>/dev/null; then
      echo "[ok]    .venv com pandas, scipy, matplotlib, scikit-posthocs"
    else echo "[falta] bibliotecas Python na .venv (rode ./setup_env.sh)"; ok=0; fi
    if [ -x .venv/bin/cmake ]; then echo "[ok]    $(.venv/bin/cmake --version | head -n1) (.venv)"
    else echo "[falta] .venv/bin/cmake (rode ./setup_env.sh)"; ok=0; fi
  else
    echo "[falta] .venv (rode ./setup_env.sh)"; ok=0
  fi

  if command -v latexmk >/dev/null; then echo "[ok]    latexmk"
  else echo "[aviso] latexmk ausente (só necessário para relatório e slides)"; fi
  if [ -f report/template_sbc/sbc-template.sty ]; then echo "[ok]    modelo SBC em report/template_sbc/"
  else echo "[aviso] modelo SBC ausente em report/template_sbc/ (necessário para compilar o relatório)"; fi
  if command -v tmux >/dev/null; then echo "[ok]    tmux"
  else echo "[aviso] tmux ausente (opcional: sudo apt install tmux)"; fi
  if command -v Rscript >/dev/null && Rscript -e 'library(irace)' >/dev/null 2>&1; then
    echo "[info]  irace disponível"
  else echo "[info]  irace indisponível: calibração sequencial"; fi

  if [ "$ok" = 1 ]; then echo "Ambiente OK."; return 0
  else echo "Ambiente incompleto."; return 1; fi
}

if [ "${1:-}" = "--check" ]; then check; exit $?; fi

PYTHON="${PYTHON:-python3}"
if [ ! -x .venv/bin/python ]; then
  echo "Criando .venv com $PYTHON ..."
  "$PYTHON" -m venv .venv || { echo "Falha ao criar a .venv"; exit 1; }
fi
.venv/bin/python -m pip install --upgrade pip >/dev/null || exit 1
if [ -f requirements.txt ]; then
  echo "Instalando as versões fixadas em requirements.txt"
  .venv/bin/python -m pip install -r requirements.txt || { echo "Falha ao instalar pacotes"; exit 1; }
else
  echo "Instalando: $PY_PKGS"
  .venv/bin/python -m pip install $PY_PKGS || { echo "Falha ao instalar pacotes"; exit 1; }
fi
check
