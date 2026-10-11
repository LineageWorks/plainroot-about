#!/usr/bin/env python3

import os
import re
import subprocess
import sys
from pathlib import Path


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def message_counts(msgfmt: str, catalog: Path) -> dict[str, int]:
    result = subprocess.run(
        [msgfmt, "--check", "--check-format", "--statistics", "-o", os.devnull,
         str(catalog)],
        capture_output=True,
        text=True,
        check=False,
    )
    output = result.stdout + result.stderr
    if result.returncode != 0:
        fail(f"{catalog.name} failed msgfmt checks:\n{output.strip()}")
    counts = {"translated": 0, "untranslated": 0, "fuzzy": 0}
    for count, state in re.findall(
        r"\b(\d+)\s+(translated|untranslated|fuzzy)(?: messages?| translations?)\b",
        output,
    ):
        counts[state] += int(count)
    return counts


def main() -> None:
    if len(sys.argv) != 3:
        fail("usage: check_catalogs.py PO_DIRECTORY MSGFMT")
    po_dir = Path(sys.argv[1])
    msgfmt = sys.argv[2]
    required = {"de", "ru", "ar", "he"}

    catalogs = {path.stem: path for path in po_dir.glob("*.po")}
    if set(catalogs) != required:
        fail(f"expected catalogs {sorted(required)}, found {sorted(catalogs)}")

    linguas = {
        token
        for line in (po_dir / "LINGUAS").read_text(encoding="utf-8").splitlines()
        for token in [line.partition("#")[0].strip()]
        if token
    }
    if linguas != required:
        fail(f"LINGUAS has {sorted(linguas)}, expected {sorted(required)}")

    meson_text = (po_dir / "meson.build").read_text(encoding="utf-8")
    match = re.search(r"languages\s*:\s*\[([^\]]*)\]", meson_text)
    if match is None:
        fail("could not find the gettext language list in po/meson.build")
    meson_languages = set(re.findall(r"['\"]([a-z]{2})['\"]", match.group(1)))
    if meson_languages != required:
        fail(
            f"Meson languages has {sorted(meson_languages)}, "
            f"expected {sorted(required)}"
        )

    source = message_counts(msgfmt, po_dir / "plainroot-about.pot")
    source_total = sum(source.values())
    if source_total == 0:
        fail("the POT catalog contains no messages")

    for language, catalog in sorted(catalogs.items()):
        counts = message_counts(msgfmt, catalog)
        if (counts["translated"] != source_total or counts["untranslated"] or
                counts["fuzzy"]):
            fail(
                f"{language} is incomplete: {counts['translated']} translated, "
                f"{counts['untranslated']} untranslated, {counts['fuzzy']} fuzzy; "
                f"expected {source_total} finished translations"
            )

    print(f"PASS: all {source_total} About messages are translated in de, ru, ar, he")


if __name__ == "__main__":
    main()
