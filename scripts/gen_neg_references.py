# -*- coding: utf-8 -*-
"""Generate reference fields for negative-temperature fixtures.

For every fixture passed in, writes two reference sets mirroring the two
globally-switchable conventions:
  reference.neg_keep.csv  — raw FTCS field, true negative samples retained
  reference.neg_floor.csv — every negative sample clamped to zero
and also writes reference.csv equal to the keep set (the default authority).

The FTCS update order matches solver/src/main_solve.cpp exactly:
step_explicit -> apply_sources -> apply_boundary, cur/nxt swapped each step.
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIX = ROOT / "data" / "fixtures"

NEG_FIXTURES = ["neg_deep", "neg_multi", "pos_warm_control"]


def parse_spec(path: Path) -> dict:
    spec = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        key, val = line.split()
        spec[key] = float(val) if "." in val else int(val)
    return spec


def parse_boundary(path: Path) -> dict:
    bc = {}
    edge_cn = {"西": "west", "东": "east", "南": "south", "北": "north"}
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        edge, mode = parts[0], parts[1]
        edge = edge_cn.get(edge, edge)
        value = float(parts[2]) if len(parts) > 2 else 0.0
        bc[edge] = (mode, value)
    return bc


def parse_sources(path: Path) -> list[tuple[int, int, float]]:
    out = []
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        i, j, power = line.split()[:3]
        out.append((int(i), int(j), float(power)))
    return out


def step_explicit(cur, nxt, nx, ny, alpha, dx, dy, dt):
    rx = alpha * dt / (dx * dx)
    ry = alpha * dt / (dy * dy)
    for j in range(1, ny - 1):
        for i in range(1, nx - 1):
            c = cur[j][i]
            lap = rx * (cur[j][i + 1] - 2.0 * c + cur[j][i - 1]) + ry * (
                cur[j + 1][i] - 2.0 * c + cur[j - 1][i]
            )
            nxt[j][i] = c + lap
    for j in range(ny):
        nxt[j][0] = cur[j][0]
        nxt[j][nx - 1] = cur[j][nx - 1]
    for i in range(nx):
        nxt[0][i] = cur[0][i]
        nxt[ny - 1][i] = cur[ny - 1][i]


def apply_sources(field, sources, dt):
    for i, j, power in sources:
        field[j][i] += power * dt


def apply_boundary(f, bc, nx, ny):
    def edge(side, i, j, inner_i, inner_j):
        mode, value = bc[side]
        f[j][i] = value if mode in ("fixed", "dirichlet", "定值") else f[inner_j][inner_i]

    for j in range(ny):
        edge("west", 0, j, 1, j)
        edge("east", nx - 1, j, nx - 2, j)
    for i in range(nx):
        edge("south", i, 0, i, 1)
        edge("north", i, ny - 1, i, ny - 2)


def run_case(spec, bc, sources):
    nx, ny = spec["nx"], spec["ny"]
    cur = [[0.0 for _ in range(nx)] for _ in range(ny)]
    apply_boundary(cur, bc, nx, ny)
    nxt = [row[:] for row in cur]
    for _ in range(spec["steps"]):
        step_explicit(cur, nxt, nx, ny, spec["alpha"], spec["dx"], spec["dy"], spec["dt"])
        apply_sources(nxt, sources, spec["dt"])
        apply_boundary(nxt, bc, nx, ny)
        cur, nxt = nxt, cur
    return cur


def write_csv(path: Path, field):
    path.write_text(
        "\n".join(",".join(f"{v:.10f}" for v in row) for row in field) + "\n",
        encoding="utf-8",
    )


def stats(field):
    flat = [v for row in field for v in row]
    return min(flat), sum(1 for v in flat if v < 0.0), sum(1 for v in flat if v > 0.0)


def main() -> None:
    targets = sys.argv[1:] or NEG_FIXTURES
    for name in targets:
        d = FIX / name
        spec = parse_spec(d / "grid_spec.txt")
        bc = parse_boundary(d / "boundary.txt")
        sources = parse_sources(d / "sources.txt")
        raw = run_case(spec, bc, sources)
        floored = [[max(0.0, v) for v in row] for row in raw]

        write_csv(d / "reference.neg_keep.csv", raw)
        write_csv(d / "reference.neg_floor.csv", floored)
        # default authority is neg_keep; run_cap_check reads reference.csv
        write_csv(d / "reference.csv", raw)

        mn, neg, pos = stats(raw)
        fmn, fneg, fpos = stats(floored)
        print(
            f"{name}: keep min={mn:.6f} neg={neg} pos={pos} | "
            f"floor min={fmn:.6f} neg={fneg} pos={fpos}"
        )


if __name__ == "__main__":
    main()
