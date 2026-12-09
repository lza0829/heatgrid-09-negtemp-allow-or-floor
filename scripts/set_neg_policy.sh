#!/usr/bin/env bash
# 负温口径拨档：neg_keep（负值可交付）/ neg_floor（负值改零）
# 用法: bash scripts/set_neg_policy.sh neg_keep|neg_floor
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TARGET="${1:-}"
if [[ "$TARGET" != "neg_keep" && "$TARGET" != "neg_floor" ]]; then
  echo "usage: $0 neg_keep|neg_floor" >&2
  exit 2
fi
cat > "$ROOT/data/neg_policy.txt" <<EOF
# 负温对外口径全局权威（唯一拨档点）
#   neg_keep  = 负值可交付：截面与帽内保留真实负样点，不得抬成零再报过
#   neg_floor = 负值改零：凡算成负的样点对外必须为零，帽内与并表按改零后的场裁定
# 求解器、帽内校核、批跑、双槽、通关并表全部读本文件；命令行显式参数可临时覆盖。
policy $TARGET
EOF
echo "NEG_POLICY=$TARGET"
