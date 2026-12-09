#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
FIX="${1:-$ROOT/data/fixtures}"
OUT="${2:-$ROOT/data/runs/cap_out.csv}"
BIN="$ROOT/build/normal/heat_solve"
CAP="$(tr -d '[:space:]' < "$FIX/err_cap.txt")"
# 帽内裁定与截面必须同一负温口径：统一读全局权威，禁止偷偷落回另一套
NEG_POLICY="${NEG_POLICY:-$(sed -n 's/^policy[[:space:]]*//p' "$ROOT/data/neg_policy.txt" | tr -d '[:space:]')}"
# 参考场按听边选取：floor 口径用抬零参考，其余用真实负样点参考
if [[ "$NEG_POLICY" == "neg_floor" && -f "$FIX/reference.neg_floor.csv" ]]; then
  REF="$FIX/reference.neg_floor.csv"
elif [[ -f "$FIX/reference.neg_keep.csv" ]]; then
  REF="$FIX/reference.neg_keep.csv"
else
  REF="$FIX/reference.csv"
fi
"$BIN" "$FIX/grid_spec.txt" "$FIX/boundary.txt" "$FIX/sources.txt" \
  "$REF" "$OUT" "$CAP" "$NEG_POLICY"
