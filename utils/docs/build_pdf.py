#!/usr/bin/env python3
import argparse
from pathlib import Path
import re
import shutil
import subprocess
import sys

# --- Configuration ---
BUILD_DIR = Path("build-zen")
TEMPLATE_FILE = Path("my-template.typ")
OUTPUT_PDF = Path("output.pdf")
MITEX_IMPORT = '#import "@preview/mitex:0.2.8": *\n'

# Default filenames to always exclude (e.g., ["changelog.md", "draft.md"])
DEFAULT_SKIP = []

ADMONITION_PATTERN = re.compile(
    r'#quote\(block:\s*true\)\[\s*\\\[!(NOTE|TIP|IMPORTANT|WARNING|CAUTION|DANGER)\\\]\s*\\?\n(.*?)\n\]',
    re.DOTALL,
)

IMAGE_PATTERN = re.compile(r'#fit-image\("([^"]+)"[^)\n]*\)')


def drop_missing_images(content, directory):
    """Remove images whose file is not there, Typst stops on them. The pictures
    of the geometry are made by CI and are not part of the repository."""

    def keep_or_drop(match):
        if (directory / match.group(1)).exists():
            return match.group(0)
        print(f"Skipping missing image: {match.group(1)}")
        return ""

    return IMAGE_PATTERN.sub(keep_or_drop, content)


def parse_args():
    parser = argparse.ArgumentParser(
        description="Build PDF from Zensical docs with mitex & admonition fixes."
    )
    parser.add_argument(
        "--skip",
        nargs="+",
        default=[],
        help="Markdown or Typst filenames to exclude (e.g., --skip draft.md changelog.md)",
    )
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        default=OUTPUT_PDF,
        help=f"Output PDF path (default: {OUTPUT_PDF})",
    )
    return parser.parse_args()


def normalize_skip_names(skip_list):
    """Normalize 'foo.md', 'docs/foo.md', or 'foo.typ' to 'foo.typ'."""
    normalized = set()
    for item in skip_list:
        stem = Path(item).stem
        normalized.add(f"{stem}.typ")
    return normalized


def main():
    args = parse_args()
    skip_typ_names = normalize_skip_names(DEFAULT_SKIP + args.skip)

    # 1. Clean previous build directory so stale .typ files don't linger
    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)

    # 2. Generate Typst source files via zensical2pdf
    cmd = ["zensical2pdf", "--build-dir", str(BUILD_DIR)]
    if TEMPLATE_FILE.exists():
        cmd.extend(["--template", str(TEMPLATE_FILE)])

    print(f"Running: {' '.join(cmd)}")
    subprocess.run(cmd, check=False)

    if not BUILD_DIR.exists():
        print(
            "Error: build directory was not created. Check zensical2pdf output above.",
            file=sys.stderr,
        )
        sys.exit(1)

    # 3. Locate the root .typ file (the one containing '#include')
    typ_files = list(BUILD_DIR.glob("**/*.typ"))
    root_file = None
    for f in typ_files:
        if "#include" in f.read_text(encoding="utf-8"):
            root_file = f
            break

    if not root_file:
        print(
            f"Error: Could not find root .typ file in {BUILD_DIR}/",
            file=sys.stderr,
        )
        sys.exit(1)

    print(f"Detected root Typst file: {root_file}")

    # 4. Remove skipped files from the root .typ file's #include statements
    if skip_typ_names:
        root_lines = root_file.read_text(encoding="utf-8").splitlines(
            keepends=True
        )
        filtered_lines = []
        for line in root_lines:
            if "#include" in line and any(
                name in line for name in skip_typ_names
            ):
                print(f"Skipping include: {line.strip()}")
                continue
            filtered_lines.append(line)
        root_file.write_text("".join(filtered_lines), encoding="utf-8")

    # 5. Post-process remaining chapter .typ files (mitex import, GitHub admonitions,
    #    missing images)
    for f in typ_files:
        if f == root_file or f.name == "template.typ" or f.name in skip_typ_names:
            continue

        content = f.read_text(encoding="utf-8")

        if MITEX_IMPORT.strip() not in content:
            content = MITEX_IMPORT + content

        content = ADMONITION_PATTERN.sub(
            lambda m: (
                f'#admonition("{m.group(1).lower()}",'
                f' "{m.group(1).title()}")[\n{m.group(2)}\n]'
            ),
            content,
        )

        content = drop_missing_images(content, f.parent)

        f.write_text(content, encoding="utf-8")

    # 6. Compile final PDF with Typst
    compile_cmd = ["typst", "compile", str(root_file), str(args.output)]
    print(f"Compiling PDF: {' '.join(compile_cmd)}")
    subprocess.run(compile_cmd, check=True)
    print(f"Done! Created {args.output}")


if __name__ == "__main__":
    main()
