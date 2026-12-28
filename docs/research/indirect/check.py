"""Exercise the pinned ELK generator in a private CPU-only scratch directory."""
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
SRC = Path("src/intel/compiler/elk/elk_vec4_generator.cpp")
SHA = "3561d0aa41dbf2a2ba882347a910e5c816e4d15158572f18112f5c3c78309028"


def run(root):
    original = (root / SRC).read_bytes()
    if hashlib.sha256(original).hexdigest() != SHA:
        raise SystemExit("Unexpected generator. Use Mesa fdf425f62482414d8de33b623f2519819b5cb6a0.")
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        source = work / SRC
        source.parent.mkdir(parents=True)
        for tag in ("base", "A", "B", "AB"):
            source.write_bytes(original)
            for letter, patch in (("A", "A-byte-units.patch"), ("B", "B-signed-lanes.patch")):
                if letter in tag:
                    subprocess.run(["git", "apply", "--whitespace=error", HERE / patch],
                                   cwd=work, check=True)
            data = source.read_text()
            start = data.index("static void\ngenerate_mov_indirect(")
            end = data.index("\n}", start) + 2
            (work / f"{tag}.inc").write_text(data[start:end] + "\n")
        subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-O2", "-fsanitize=undefined", "-fno-sanitize-recover=all",
                        "-I", work, HERE / "capture.cpp", "-o", work / "check"],
                       cwd=work, check=True)
        subprocess.run([work / "check"], cwd=work, check=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python3 check.py /path/to/mesa")
    run(Path(sys.argv[1]))
