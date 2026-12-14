"""Run against a temporary document in a Linux pseudo-terminal."""
import os
from pathlib import Path
import subprocess
import tempfile

editor = Path("./texteditor").resolve()


def run(commands):
    subprocess.run(["script", "-qec", '"$EDITOR_BIN" sample', "/dev/null"],
                   env=dict(os.environ, TERM="xterm", EDITOR_BIN=str(editor)), input=commands + b"Q\nE\n",
                   stdout=subprocess.DEVNULL, timeout=15, check=True)


with tempfile.TemporaryDirectory() as folder:
    os.chdir(folder)
    doc = Path("sample")
    doc.write_bytes(b"aaa\nbbb\nccc\nddd\n")
    run(b"I\n3\nxxx\nD\n2\nR\n3\n3\ny\nG\nP\nS\n")
    assert doc.read_bytes() == b"aaa\nccc\nxxy\nddd\n"
    doc.write_bytes(b"")
    run(b"D\nI\nfirst\n" + b"I\n0\na\nD\n1\n" * 5 + b"S\n")
    assert doc.read_bytes() == b"first\n"
    doc.write_bytes(b"keep\r\nthis")
    Path("bad").write_bytes(b"x" * 40)
    run(b"E bad\nE missing\nS\n")
    assert doc.read_bytes() == b"keep\r\nthis"
    assert Path("bad").read_bytes() == b"x" * 40 and not Path("missing").exists()
    doc.write_bytes(b"a\n" * 100)
    run(b"qI\n1\nqD\n1\nqI\n0\nz\nqS\nq")
    assert doc.read_bytes() == b"z\n" + b"a\n" * 99
print("Editor tests passed")
