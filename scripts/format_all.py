"""Formats (or checks) every C++ source with the repository's .clang-format.

Usage:
    python scripts/format_all.py           # rewrite files in place
    python scripts/format_all.py --check   # exit 1 if any file needs formatting
"""

import argparse
import multiprocessing
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SOURCE_DIRS = ("src", "src-android", "src-windows", "src-test")
EXTENSIONS = (".cpp", ".h")
FILES_PER_TASK = 50


def collect_files(root: Path) -> list[str]:
    return sorted(
        str(path)
        for directory in SOURCE_DIRS
        for path in (root / directory).rglob("*")
        if path.suffix in EXTENSIONS
    )


def run_batch(clang_format: str, files: list[str], check: bool) -> bool:
    args = [clang_format, "--dry-run", "--Werror"] if check else [clang_format, "-i"]
    return subprocess.run([*args, *files]).returncode == 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="do not modify files")
    parser.add_argument("--clang-format", default="clang-format")
    options = parser.parse_args()

    files = collect_files(Path(__file__).resolve().parent.parent)
    print(f"{'Checking' if options.check else 'Formatting'} {len(files)} files")

    batches = [files[i : i + FILES_PER_TASK] for i in range(0, len(files), FILES_PER_TASK)]
    workers = max(1, multiprocessing.cpu_count() - 2)
    with ThreadPoolExecutor(max_workers=workers) as executor:
        results = list(executor.map(lambda batch: run_batch(options.clang_format, batch, options.check), batches))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
