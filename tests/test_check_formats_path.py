"""Regression test: check_formats.py must not use a hardcoded Windows path.

The script originally opened ``r'c:\\Users\\spatchava\\...'`` which only
works on the original author's Windows machine.  It must resolve apps.json
relative to its own location so it works on any platform, and from any
working directory.
"""

import ast
import os
import subprocess
import sys
import tempfile

SCRIPT = os.path.normpath(os.path.join(
    os.path.dirname(__file__), os.pardir,
    "scripts", "check_formats.py",
))


def test_no_hardcoded_windows_path():
    with open(SCRIPT, encoding="utf-8") as f:
        source = f.read()

    tree = ast.parse(source, SCRIPT)
    for node in ast.walk(tree):
        if isinstance(node, ast.Constant) and isinstance(node.value, str):
            val = node.value.lower()
            assert "c:\\users" not in val and "c:/users" not in val, (
                f"Hardcoded Windows path found on line {node.lineno}: {node.value!r}"
            )


def test_script_runs_from_an_unrelated_working_directory():
    """The script must not depend on the caller's working directory.

    Running from the repository root would pass even if the script
    regressed to a CWD-relative ``data/apps.json``, because that path
    happens to resolve there.  Launch it from elsewhere instead.
    """
    with tempfile.TemporaryDirectory() as elsewhere:
        result = subprocess.run(
            [sys.executable, "-I", SCRIPT],
            capture_output=True, text=True, timeout=30,
            cwd=elsewhere,
        )
    assert result.returncode == 0, (
        f"check_formats.py failed when launched from {elsewhere!r} "
        f"(rc={result.returncode}):\n{result.stderr}"
    )
