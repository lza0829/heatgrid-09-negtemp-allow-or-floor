"""
热格控制面：只回 title/summary/lines/table/report/ok，禁止把原始结构包甩给页面。
"""

from __future__ import annotations

from typing import Any

from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware

from harness import suite

app = FastAPI(title="热格", version="0.1.0")
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)


def ui_only(payload: dict) -> dict:
    out: dict[str, Any] = {
        "title": payload.get("title") or "",
        "summary": payload.get("summary") or "",
        "lines": list(payload.get("lines") or []),
    }
    if payload.get("table") is not None:
        out["table"] = payload["table"]
    if payload.get("report"):
        out["report"] = payload["report"]
    if "ok" in payload:
        out["ok"] = bool(payload["ok"])
    return out


@app.get("/api/health")
def health():
    return ui_only(
        {
            "title": "健康",
            "summary": "热格控制面可用",
            "lines": ["二维热传导格网观测就绪"],
            "ok": True,
        }
    )


@app.get("/api/grid")
def api_grid():
    return ui_only(suite.catalog_view())


@app.post("/api/profile")
def api_profile():
    return ui_only(suite.run_solve())


@app.get("/api/error")
def api_error():
    return ui_only(suite.error_view())


@app.get("/api/boundary")
def api_boundary():
    return ui_only(suite.boundary_view())


@app.get("/api/sources")
def api_sources():
    return ui_only(suite.sources_view())


@app.post("/api/memory")
def api_memory():
    return ui_only(suite.asan_view())


@app.post("/api/suite")
def api_suite():
    return ui_only(suite.suite_view())


@app.post("/api/dual")
def api_dual():
    return ui_only(suite.dual_slot_view())


@app.post("/api/batch")
def api_batch():
    return ui_only(suite.batch_fields_view())


@app.get("/api/neg-policy")
def api_neg_policy():
    policy = suite.current_neg_policy()
    cn = suite.NEG_FLOOR_CN if policy == suite.NEG_FLOOR else suite.NEG_KEEP_CN
    return ui_only(
        {
            "title": "负温听边",
            "summary": f"当前口径：{cn}（{policy}）",
            "lines": [
                f"权威文件 data/neg_policy.txt：{policy}",
                "neg_keep＝负值可交付，保留真实负样点" if policy == suite.NEG_KEEP
                else "neg_floor＝负值改零，对外负样点一律为零",
                "截面、帽内、批跑、双槽、并表共用此口径",
            ],
            "ok": True,
            "neg_policy": policy,
        }
    )


@app.post("/api/neg-gate")
def api_neg_gate():
    return ui_only(suite.neg_gate_view())


@app.get("/api/guide")
def api_guide():
    return ui_only(suite.guide_view())
