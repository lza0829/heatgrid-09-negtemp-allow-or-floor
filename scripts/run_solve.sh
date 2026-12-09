#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$ROOT/build/normal/heat_solve}"
OUT="${2:-$ROOT/data/runs/out.csv}"
mkdir -p "$(dirname "$OUT")"
ERR_CAP="$(tr -d '[:space:]' < "$ROOT/data/fixtures/err_cap.txt")"
# 负温口径来自全局权威文件；允许外部用 NEG_POLICY 临时覆盖
NEG_POLICY="${NEG_POLICY:-$(sed -n 's/^policy[[:space:]]*//p' "$ROOT/data/neg_policy.txt" | tr -d '[:space:]')}"
"$BIN" \
  "$ROOT/data/fixtures/grid_spec.txt" \
  "$ROOT/data/fixtures/boundary.txt" \
  "$ROOT/data/fixtures/sources.txt" \
  "$ROOT/data/fixtures/reference.csv" \
  "$OUT" \
  "$ERR_CAP" \
  "$NEG_POLICY"
