#!/usr/bin/env bash
set -euo pipefail
# 多场次批跑入口：逐个夹具跑帽内，汇总到 batch_summary.txt
# 支持两种布局：LIST 下含若干夹具子目录，或 LIST 本身是一个平铺夹具。
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LIST="${1:-$ROOT/data/fixtures/batch_two_good_one_bad}"
OUTDIR="$ROOT/data/runs/batch"
mkdir -p "$OUTDIR"
: > "$OUTDIR/batch_summary.txt"
NEG_POLICY="${NEG_POLICY:-$(sed -n 's/^policy[[:space:]]*//p' "$ROOT/data/neg_policy.txt" | tr -d '[:space:]')}"
export NEG_POLICY

run_one() {
  local d="$1"
  local name
  name="$(basename "$d")"
  [[ -f "$d/grid_spec.txt" ]] || return 0
  set +e
  "$ROOT/scripts/run_cap_check.sh" "$d" "$OUTDIR/${name}.csv" >>"$OUTDIR/batch_summary.txt" 2>&1
  echo "EXIT_$name=$?" >>"$OUTDIR/batch_summary.txt"
  set -e
}

if [[ -f "$LIST/grid_spec.txt" ]]; then
  run_one "$LIST"
elif [[ -d "$LIST" ]]; then
  for d in "$LIST"/*; do
    [[ -d "$d" ]] || continue
    run_one "$d"
  done
fi
echo "BATCH_DONE policy=$NEG_POLICY"
