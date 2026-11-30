#!/usr/bin/env python3
"""Focused test for tools/train_transcript_tokens.py's token limit."""

import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def test_token_count_is_capped():
    result = subprocess.run(
        [sys.executable, str(ROOT / "tools" / "train_transcript_tokens.py"),
         "--corpus-dir", str(ROOT / "tests" / "fixtures"), "--tokens", "200"],
        text=True, capture_output=True,
    )
    assert result.returncode != 0
    assert "--tokens" in result.stderr and "128" in result.stderr, result.stderr


if __name__ == "__main__":
    test_token_count_is_capped()
    print("train_transcript_tokens tests passed.")
