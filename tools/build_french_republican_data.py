#!/usr/bin/env python3
# © 2026 Unicode, Inc. and others.
# License & terms of use: http://www.unicode.org/copyright.html

"""Rebuild the Android 15 development calendar resources.

Run from any directory with genrb and icupkg on PATH. The input is the original
icudt75l.dat from android-15.0.0_r36 or its matching com.android.i18n APEX.
ICU 79.1 tools produce the data file checked into this branch.
"""

import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import tempfile


RESOURCES = {
    "locales": ("en", "fr", "root"),
    "lang": ("en", "fr"),
    "misc": ("keyTypeData", "supplementalData"),
}
R36_DIGEST = "2f00bf34d1a7d3cc4904205ffea76684f09d0e348db6c99195630c0b3a265fe5"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path, help="stock icudt75l.dat")
    parser.add_argument("output", type=Path, help="destination ICU data package")
    args = parser.parse_args()
    if args.original.resolve() == args.output.resolve():
        parser.error("Choose an output path distinct from the original.")
    if hashlib.sha256(args.original.read_bytes()).hexdigest() != R36_DIGEST:
        parser.error("Expected the Android 15 r36 ICU package.")
    source = Path(__file__).resolve().parents[1] / "icu4c/source/data"
    with tempfile.TemporaryDirectory(prefix="icu-frrev-") as directory:
        work = Path(directory)
        resources = work / "resources"
        resources.mkdir()
        pool_names = work / "pools.txt"
        pool_names.write_text("pool.res\nlang/pool.res\n")
        # Android keeps time zone dependencies in the separate tzdata APEX.
        subprocess.run(["icupkg", "--ignore-deps", "-d", resources, "-x", pool_names,
                        args.original], check=True)

        names = []
        for group, bundles in RESOURCES.items():
            prefix = Path("lang") if group == "lang" else Path()
            destination = resources / prefix
            for bundle in bundles:
                command = ["genrb", "-q", "--formatVersion", "3", "-d", destination]
                if group != "misc":
                    command.extend(["--usePoolBundle", destination])
                subprocess.run(command + [source / group / (bundle + ".txt")], check=True)
                names.append((prefix / (bundle + ".res")).as_posix())

        manifest = work / "updated.txt"
        manifest.write_text("\n".join(names) + "\n")
        package = work / "icudt75l.dat"
        subprocess.run(["icupkg", "--ignore-deps", "-s", resources, "-a", manifest,
                        args.original, package], check=True)
        shutil.copyfile(package, args.output)


if __name__ == "__main__":
    main()
