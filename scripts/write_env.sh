#!/usr/bin/env bash
# Grava results/ambiente.txt: máquina, sistema, compilador, flags e hash dos fontes.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
{
    echo "data: $(date '+%Y-%m-%d %H:%M:%S %z')"
    echo "cpu: $(LC_ALL=C lscpu | sed -n 's/^Model name:[[:space:]]*//p')"
    echo "threads: $(nproc) (execução sequencial: uma execução por vez)"
    echo "ram: $(LC_ALL=C free -h | awk '/^Mem:/{print $2}')"
    echo "sistema: $(. /etc/os-release && echo "$PRETTY_NAME"), kernel $(uname -r)"
    echo "compilador: $(g++ --version | head -1)"
    echo "cmake: $(.venv/bin/cmake --version | head -1)"
    echo "build: $(sed -n 's/^CMAKE_BUILD_TYPE:STRING=//p' build/CMakeCache.txt), flags: -std=c++17 -O3 -march=native"
    echo "python: $(.venv/bin/python --version 2>&1)"
    echo "sha256 dos fontes (sha256sum src/* | sha256sum): $(sha256sum src/* | sha256sum | cut -d' ' -f1)"
    echo "mkp_brkga: $(build/mkp_brkga --version)"
} > results/ambiente.txt
cat results/ambiente.txt
