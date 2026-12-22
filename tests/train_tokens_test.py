#!/usr/bin/env python3
"""Focused tests for tools/train_transcript_tokens.py's token limit and index tables."""

import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import train_transcript_tokens as trainer  # noqa: E402


def test_index_tables_match_the_runtime():
    path = ROOT / "src" / "transcript_codec.c"
    tables = trainer.index_tables(trainer.load_runtime_tokens(path))
    for name, table in zip(("token_order", "token_starts"), tables):
        body = re.search(name + r"\[[^]]*\] = \{(.*?)\};", path.read_text(), re.S).group(1)
        assert [int(value) for value in re.findall(r"\d+", body)] == table, name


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
    test_index_tables_match_the_runtime()
    print("train_transcript_tokens tests passed.")
