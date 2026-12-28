#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -fvisibility=hidden -fno-exceptions -fno-rtti -fPIC -shared -Wl,-z,defs,-z,relro,-z,now missables.cpp -o ../libmissables.so
