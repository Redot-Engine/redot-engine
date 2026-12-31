#!/usr/bin/env python3
"""Embed the UnityEngine compatibility C# sources into a C++ header.

Usage:
    python embed_compat.py [output_header]

The generated header lets the Unity importer materialize the compatibility
layer into baked Redot projects without depending on engine source files at
runtime.
"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
COMPAT_ROOT = os.path.join(HERE, "..", "compat")
SOURCES_ROOT = os.path.join(COMPAT_ROOT, "UnityEngine")
DEFAULT_OUTPUT = os.path.join(HERE, "..", "compat_sources.h")

COPYRIGHT_HEADER = """/**************************************************************************/
/*  compat_sources.h                                                      */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             REDOT ENGINE                               */
/*                        https://redotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2024-present Redot Engine contributors                   */
/*                                          (see REDOT_AUTHORS.md)        */
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

// clang-format off
"""


def _raw_string(delimiter, text):
    # Keep generated raw strings portable and avoid accidentally terminating
    # the literal if the delimiter appears in a source comment.
    while ")" + delimiter + '"' in text:
        delimiter += "X"
    return 'R"' + delimiter + "(" + text + ")" + delimiter + '"'


def _raw_string_chunks(delimiter, text, max_bytes=8000):
    # MSVC limits a single string literal to 16380 bytes; adjacent literals
    # are concatenated by the compiler, so split large files into UTF-8 safe
    # chunks while preserving the exact contents. Split at line boundaries so
    # embedded text stays identical to the source files and avoids splitting
    # identifiers across chunks.
    chunks = []
    current = []
    current_bytes = 0
    for line in text.splitlines(keepends=True):
        encoded = line.encode("utf-8")
        if len(encoded) > max_bytes:
            # Fall back to character splitting for unusually long lines.
            for character in line:
                character_bytes = len(character.encode("utf-8"))
                if current and current_bytes + character_bytes > max_bytes:
                    chunks.append("".join(current))
                    current = []
                    current_bytes = 0
                current.append(character)
                current_bytes += character_bytes
            continue
        if current and current_bytes + len(encoded) > max_bytes:
            chunks.append("".join(current))
            current = []
            current_bytes = 0
        current.append(line)
        current_bytes += len(encoded)
    if current or not chunks:
        chunks.append("".join(current))
    return "\n".join(_raw_string(delimiter, chunk) for chunk in chunks)


def main():
    output = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_OUTPUT
    entries = []
    for root, dirs, files in os.walk(SOURCES_ROOT):
        dirs.sort()
        for name in sorted(files):
            if not name.endswith(".cs"):
                continue
            absolute = os.path.join(root, name)
            relative = os.path.relpath(absolute, SOURCES_ROOT).replace(os.sep, "/")
            with open(absolute, "r", encoding="utf-8-sig") as handle:
                entries.append((relative, handle.read()))

    license_path = os.path.join(COMPAT_ROOT, "LICENSE")
    with open(license_path, "r", encoding="utf-8-sig") as handle:
        license_text = handle.read()

    lines = [
        COPYRIGHT_HEADER.rstrip("\n"),
        "",
        "// Generated by tools/embed_compat.py. Do not edit by hand.",
        "",
        "namespace UnityCompatData {",
        "",
        "struct SourceFile {",
        "\tconst char *path;",
        "\tconst char *contents;",
        "};",
        "",
        "static const SourceFile kFiles[] = {",
    ]
    for relative, contents in entries:
        lines.append(
            "\t{ %s, %s },"
            % (
                _raw_string("UNITYPATH", relative),
                _raw_string_chunks("UNITYSRC", contents),
            )
        )
    lines.append("};")
    lines.append("static const int kFileCount = %d;" % len(entries))
    lines.append("")
    lines.append("static const char *const kLicense = %s;" % _raw_string_chunks("UNITYLIC", license_text))
    lines.append("")
    lines.append("} // namespace UnityCompatData")
    lines.append("")
    lines.append("// clang-format on")
    lines.append("")

    with open(output, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))


if __name__ == "__main__":
    main()
