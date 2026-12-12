"""Diagnostic entry point for launching the XWE editor."""
from __future__ import annotations

import pathlib
import sys
import traceback


def main() -> int:
    root = pathlib.Path(__file__).resolve().parents[2]
    if str(root) not in sys.path:
        sys.path.insert(0, str(root))
    try:
        from .main import main as run_editor
        return int(run_editor())
    except BaseException:
        details = traceback.format_exc()
        log_path = root / "editor_startup.log"
        try:
            log_path.write_text(details, encoding="utf-8")
        except OSError:
            log_path = pathlib.Path.cwd() / "editor_startup.log"
            try:
                log_path.write_text(details, encoding="utf-8")
            except OSError:
                pass
        print("XWE Editor failed during startup.")
        print(details)
        print(f"Startup traceback: {log_path}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
