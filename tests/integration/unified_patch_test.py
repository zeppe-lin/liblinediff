#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later

"""Verify that GNU patch applies liblinediff unified output exactly."""

from __future__ import annotations

import pathlib
import random
import subprocess
import sys
import tempfile


def render(helper: pathlib.Path, old: pathlib.Path, new: pathlib.Path) -> bytes:
    result = subprocess.run(
        [str(helper), str(old), str(new), "target", "target", "3"],
        check=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    return result.stdout


def apply_case(helper: pathlib.Path, patch: pathlib.Path,
               old_bytes: bytes, new_bytes: bytes, serial: int) -> None:
    with tempfile.TemporaryDirectory(prefix="liblinediff-patch-") as directory:
        root = pathlib.Path(directory)
        old_source = root / "old-source"
        new_source = root / "new-source"
        target = root / "target"
        patch_file = root / "change.diff"

        old_source.write_bytes(old_bytes)
        new_source.write_bytes(new_bytes)
        target.write_bytes(old_bytes)
        difference = render(helper, old_source, new_source)
        patch_file.write_bytes(difference)

        if old_bytes == new_bytes:
            if difference:
                raise AssertionError(f"case {serial}: identical input emitted a diff")
        else:
            subprocess.run(
                [str(patch), "--batch", "--silent", "--forward", "-p0",
                 "-i", str(patch_file)],
                cwd=root,
                check=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
            )

        actual = target.read_bytes()
        if actual != new_bytes:
            raise AssertionError(
                f"case {serial}: patch output mismatch\n"
                f"old={old_bytes!r}\nnew={new_bytes!r}\n"
                f"actual={actual!r}\ndiff={difference!r}"
            )


def random_document(random_source: random.Random) -> bytes:
    line_count = random_source.randrange(0, 30)
    lines: list[bytes] = []
    alphabet = b"abcde 0123456789\t"
    for _ in range(line_count):
        length = random_source.randrange(0, 30)
        lines.append(bytes(random_source.choice(alphabet) for _ in range(length)))

    if not lines:
        return b""

    data = b"\n".join(lines)
    if random_source.random() < 0.8:
        data += b"\n"
    return data


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: unified_patch_test.py RENDER_HELPER PATCH", file=sys.stderr)
        return 2

    helper = pathlib.Path(sys.argv[1]).resolve()
    patch = pathlib.Path(sys.argv[2]).resolve()

    fixed = [
        (b"", b""),
        (b"", b"a\n"),
        (b"a\n", b""),
        (b"a\n", b"b\n"),
        (b"a", b"b"),
        (b"a\n", b"a"),
        (b"a", b"a\n"),
        (b"a\nb\nc\n", b"a\nx\nc\n"),
        (b"\n\n", b"\nchanged\n"),
        (b"a\r\nb\r\n", b"a\r\nx\r\n"),
    ]

    serial = 0
    for old_bytes, new_bytes in fixed:
        apply_case(helper, patch, old_bytes, new_bytes, serial)
        serial += 1

    random_source = random.Random(0x5A455050454C494E)
    for _ in range(1000):
        old_bytes = random_document(random_source)
        new_bytes = random_document(random_source)
        apply_case(helper, patch, old_bytes, new_bytes, serial)
        serial += 1

    print(f"verified {serial} unified diffs with {patch.name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
