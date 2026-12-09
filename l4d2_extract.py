#!/usr/bin/env python3
"""
Create a ZIP containing only files explicitly listed in authorized_files.txt.

This script does not delete, move, or modify repository files. It scans the
listed files for common dependency/configuration indicators and writes a TXT
report into the ZIP.

Usage:
    python l4d2_extract.py

Manifest format (one repository-relative path per line):
    src/some_file.cpp
    src/some_header.h

Blank lines and lines beginning with # are ignored.
Only include files you are authorized to package.
"""

from __future__ import annotations

import re
import zipfile
from pathlib import Path
from datetime import datetime, timezone

ROOT = Path(__file__).resolve().parent
MANIFEST = ROOT / "authorized_files.txt"
OUTPUT_ZIP = ROOT / "l4d2_source_analysis.zip"
REPORT_NAME = "ANALYSIS_REPORT.txt"

SOURCE_EXTENSIONS = {
    ".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx",
    ".inl", ".inc", ".m", ".mm", ".s", ".asm",
}
CONFIG_EXTENSIONS = {
    ".cmake", ".mak", ".mk", ".vcxproj", ".props", ".sln",
    ".json", ".yaml", ".yml", ".toml", ".ini", ".cfg",
}

DEPENDENCY_PATTERNS = {
    "C/C++ include directives": re.compile(r"^\s*#\s*include\s*[<\"]([^>\"]+)", re.M),
    "CMake package declarations": re.compile(r"\bfind_package\s*\(\s*([A-Za-z0-9_+-]+)", re.I),
    "CMake linked libraries": re.compile(r"\btarget_link_libraries\s*\([^)]*?\b([A-Za-z0-9_+-]+)\b", re.I | re.S),
    "Makefile library flags": re.compile(r"(?<!\S)-l([A-Za-z0-9_+-]+)"),
}

def read_manifest() -> list[Path]:
    if not MANIFEST.exists():
        MANIFEST.write_text(
            "# Add authorized repository-relative file paths, one per line.\n"
            "# Example: src/example.cpp\n",
            encoding="utf-8",
        )
        print(f"Created empty manifest: {MANIFEST.name}")
        print("Fill it with authorized file paths, then run this script again.")
        return []

    selected: list[Path] = []
    seen: set[str] = set()

    for raw_line in MANIFEST.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue

        candidate = (ROOT / line).resolve()
        try:
            candidate.relative_to(ROOT.resolve())
        except ValueError:
            print(f"Skipping path outside repository: {line}")
            continue

        if not candidate.is_file():
            print(f"Skipping missing file: {line}")
            continue

        rel = candidate.relative_to(ROOT.resolve()).as_posix()
        if rel not in seen:
            selected.append(candidate)
            seen.add(rel)

    return selected

def analyze_files(files: list[Path]) -> tuple[dict[str, set[str]], list[str]]:
    found: dict[str, set[str]] = {name: set() for name in DEPENDENCY_PATTERNS}
    notes: list[str] = []

    for path in files:
        suffix = path.suffix.lower()
        if suffix not in SOURCE_EXTENSIONS | CONFIG_EXTENSIONS:
            notes.append(f"Included non-source/config file: {path.relative_to(ROOT).as_posix()}")
            continue

        text = path.read_text(encoding="utf-8", errors="replace")
        for category, pattern in DEPENDENCY_PATTERNS.items():
            for match in pattern.findall(text):
                value = match.strip()
                if value:
                    found[category].add(value)

    return found, notes

def build_report(files: list[Path], dependencies: dict[str, set[str]], notes: list[str]) -> str:
    lines = [
        "LEFT 4 DEAD 2 REPOSITORY FILE ANALYSIS",
        "=" * 40,
        f"Generated (UTC): {datetime.now(timezone.utc).isoformat()}",
        f"Repository folder: {ROOT.name}",
        f"Files selected from manifest: {len(files)}",
        "",
        "IMPORTANT:",
        "- This report is a static scan, not proof that the project builds.",
        "- Dependency names are extracted from text patterns and may include",
        "  false positives, internal modules, or platform-specific components.",
        "- PS3 compilation requirements and compatibility must be verified separately.",
        "- Only manifest-listed files are placed in the ZIP.",
        "",
        "INCLUDED FILES",
        "-" * 40,
    ]

    if files:
        lines.extend(path.relative_to(ROOT).as_posix() for path in files)
    else:
        lines.append("(No files selected.)")

    lines.extend(["", "DEPENDENCY / CONFIGURATION INDICATORS", "-" * 40])
    for category, values in dependencies.items():
        lines.append(f"\n{category}:")
        if values:
            lines.extend(f"  - {value}" for value in sorted(values))
        else:
            lines.append("  (No matches found.)")

    lines.extend(["", "NOTES", "-" * 40])
    if notes:
        lines.extend(f"- {note}" for note in notes)
    else:
        lines.append("- No additional notes.")

    lines.extend([
        "",
        "This archive was generated without deleting or modifying repository files.",
        "Include only files you have permission to package or redistribute.",
        "",
    ])
    return "\n".join(lines)

def main() -> int:
    files = read_manifest()
    if not files:
        print("Nothing to package yet.")
        return 0

    dependencies, notes = analyze_files(files)
    report = build_report(files, dependencies, notes)

    with zipfile.ZipFile(OUTPUT_ZIP, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for path in files:
            archive.write(path, arcname=path.relative_to(ROOT).as_posix())
        archive.writestr(REPORT_NAME, report)

    print(f"Created: {OUTPUT_ZIP.name}")
    print(f"Included files: {len(files)}")
    print("Repository files were left unchanged.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
