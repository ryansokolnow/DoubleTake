#!/usr/bin/env python3
"""Run the production pose and mesh code without loading Unreal Engine."""
from pathlib import Path
import argparse
import os
import re
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sanitize", action="store_true",
                        help="enable Clang address and undefined behavior checks")
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    source = here.parents[1] / "Source" / "DoubleTake"
    # Reflect the current game types without including generated headers or
    # inventing substitutes for the Unreal geometry, component or network APIs.
    types = (source / "DTTypes.h").read_text()
    enums = re.findall(r"enum class EDT(?:Outfit|Gesture|Item)\b[^;]*;", types)
    if len(enums) != 3:
        raise ValueError("Expected the three character enums in DTTypes.h")
    with tempfile.TemporaryDirectory(prefix="doubletake-cast-") as temp:
        out = Path(temp)
        (out / "DTTypes.h").write_text("#pragma once\n" +
                                       "\n".join(enums).replace("uint8", "unsigned char") + "\n")
        flags = ["-std=c++20", "-Wall", "-Wextra", "-Wshadow", "-Werror", "-O2"]
        if args.sanitize:
            flags.extend(["-fsanitize=address,undefined", "-fno-omit-frame-pointer"])
        exe = out / "check"
        subprocess.run([os.environ.get("CXX", "clang++"), *flags, "-I", out, "-I", source,
                        here / "check_rig.cpp", source / "Cast" / "PartyRig.cpp", "-o", exe],
                       check=True)
        subprocess.run([exe], check=True)


if __name__ == "__main__":
    main()
