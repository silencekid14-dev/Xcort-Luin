#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/src"
mkdir -p ../bin/linux
g++ -std=c++17 -O2 -Wno-unused-parameter \
  -o ../bin/linux/luin \
  main.cpp AST.cpp Lexer.cpp Token.cpp Parser.cpp Interpreter.cpp \
  math.cpp time.cpp string_module.cpp random_module.cpp arrays_module.cpp \
  os_module.cpp app_module.cpp gui_stub.cpp pkg_module.cpp sxc.cpp version.cpp \
  -lm -lpthread -ldl
echo "Built ../bin/linux/luin (console)"
