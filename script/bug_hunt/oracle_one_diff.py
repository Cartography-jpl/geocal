"""Comparing normalized values (oracle_one.py, oracle_report.py)."""

import json


def close(a, b, tol):
    if a == b:
        return True
    return abs(a - b) <= tol * max(abs(a), abs(b), 1e-300) or abs(a - b) < 1e-300


def diff(a, b, tol=1e-13, path="", out=None, limit=40):
    """[(path, a, b)] where two normalized values differ."""
    if out is None:
        out = []
    if len(out) >= limit:
        return out
    if isinstance(a, bool) or isinstance(b, bool) or a is None or b is None:
        if a != b:
            out.append((path, short(a), short(b)))
    elif isinstance(a, (int, float)) and isinstance(b, (int, float)):
        if not close(a, b, tol):
            out.append((path, a, b))
    elif isinstance(a, dict) and isinstance(b, dict):
        if "exc" in a or "exc" in b:
            if a.get("exc") != b.get("exc"):
                out.append((path, short(a), short(b)))
            return out
        for k in sorted(set(a) | set(b)):
            if k not in a or k not in b:
                out.append(
                    (
                        path + "/" + k,
                        short(a.get(k, "<absent>")),
                        short(b.get(k, "<absent>")),
                    )
                )
            else:
                diff(a[k], b[k], tol, path + "/" + k, out, limit)
    elif isinstance(a, list) and isinstance(b, list):
        if len(a) != len(b):
            out.append((path + "/len", len(a), len(b)))
        else:
            n = 0
            for i, (x, y) in enumerate(zip(a, b)):
                m = len(out)
                diff(x, y, tol, f"{path}[{i}]", out, limit)
                n += len(out) > m
                if n >= 3:  # three elements of one array are enough
                    break
    elif a != b:
        out.append((path, short(a), short(b)))
    return out


def short(v):
    s = json.dumps(v) if not isinstance(v, str) else v
    return s if len(s) <= 160 else s[:160] + "..."
