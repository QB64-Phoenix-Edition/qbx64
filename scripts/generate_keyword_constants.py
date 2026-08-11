#!/usr/bin/env python3
"""Generate src/compiler/keyword_constants.hpp from KeywordEntries + Builtins + extras."""

import re
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
KEYWORDS_HPP = REPO / "src/compiler/keywords.hpp"
BUILTINS_HPP = REPO / "src/compiler/builtins.hpp"
OUTPUT_HPP = REPO / "src/compiler/keyword_constants.hpp"

TARGET_FILES = [
    "src/compiler/builtins.hpp",
    "src/compiler/code_generator.hpp",
    "src/compiler/parser.hpp",
    "src/compiler/preprocessor.hpp",
    "src/compiler/preproc_expression.hpp",
    "src/compiler/semantic_analyzer.hpp",
]

# Identifier-like strings used by the compiler that are not present in
# KeywordEntries and are not registered through Builtins::Initialize.
EXTRA_NAMES = [
    "ABS",
    "ASC",
    "ATN",
    "B",
    "BF",
    "BIN",
    "BIN$",
    "CDBL",
    "CHR",
    "CHR$",
    "CINT",
    "CLNG",
    "COMMAND",
    "COMMAND$",
    "COMMANDCOUNT",
    "COS",
    "CSNG",
    "CURDIR",
    "CURDIR$",
    "CVD",
    "CVDMBF",
    "CVI",
    "CVL",
    "CVS",
    "CVSMBF",
    "DATE$",
    "ELEMENTSIZE",
    "ENVIRON$",
    "EOF",
    "ERL",
    "ERR",
    "EXP",
    "FALSE",
    "FIX",
    "FONTHEIGHT",
    "FONTWIDTH",
    "FRE",
    "FREEFILE",
    "HEIGHT",
    "HEX",
    "HEX$",
    "INKEY$",
    "INP",
    "INP$",
    "INPUT$",
    "INSTR",
    "INSTR$",
    "INT",
    "LBOUND",
    "LCASE",
    "LCASE$",
    "LEFT",
    "LEFT$",
    "LEN",
    "LINE",
    "LOC",
    "LOF",
    "LOG",
    "LTRIM$",
    "MID",
    "MID$",
    "MKD$",
    "MKDMBF$",
    "MKI$",
    "MKL$",
    "MKS$",
    "MKSMBF$",
    "OCT$",
    "OFFSET",
    "PEEK",
    "POINT",
    "PRESERVE",
    "RETAIN",
    "RIGHT",
    "RIGHT$",
    "RND",
    "RTRIM$",
    "SADD",
    "SCREEN",
    "SCREENHEIGHT",
    "SCREENWIDTH",
    "SCREENX",
    "SCREENY",
    "SGN",
    "SHELL",
    "SIN",
    "SIZE",
    "SPACE",
    "SPACE$",
    "SQR",
    "STR",
    "STR$",
    "STRING$",
    "TAN",
    "TIME$",
    "TIMER",
    "TRIM",
    "TRIM$",
    "TRUE",
    "UBOUND",
    "UBYTE",
    "UCASE",
    "UCASE$",
    "VAL",
    "VARPTR",
    "VARSEG",
    "_ACCEPTFILEDROP",
    "_ACOS",
    "_ACOSH",
    "_ADLER32",
    "_ALLOWFULLSCREEN",
    "_ALPHA",
    "_ALPHA32",
    "_ARCCOT",
    "_ARCCSC",
    "_ARCSEC",
    "_ASIN",
    "_ASINH",
    "_ATAN2",
    "_ATANH",
    "_AUTODISPLAY",
    "_BASE64DECODE$",
    "_BASE64ENCODE$",
    "_BIN$",
    "_BLUE",
    "_BLUE32",
    "_BRIGHTNESS32",
    "_CEIL",
    "_CONSOLE",
    "_COT",
    "_COTH",
    "_CRC32",
    "_CSC",
    "_CSCH",
    "_D2G",
    "_D2R",
    "_DESKTOPHEIGHT",
    "_DESKTOPWIDTH",
    "_DEST",
    "_DIREXISTS",
    "_DISPLAY",
    "_EMBEDDED$",
    "_ERROR$",
    "_ERRORFILE$",
    "_ERRORLINE",
    "_ERRORMESSAGE$",
    "_FALSE",
    "_FILEEXISTS",
    "_FILES",
    "_FILES$",
    "_FREEIMAGE",
    "_G2D",
    "_G2R",
    "_GREEN",
    "_GREEN32",
    "_HEIGHT",
    "_HSB32",
    "_HSBA32",
    "_HUE32",
    "_IIF",
    "_INCLERRORFILE$",
    "_INCLERRORLINE",
    "_KEYDOWN",
    "_LOADIMAGE",
    "_MD5$",
    "_MEM",
    "_MEMGET",
    "_MEMIMAGE",
    "_MESSAGEBOX$",
    "_MOUSEBUTTON",
    "_MOUSEINPUT",
    "_MOUSEWHEEL",
    "_MOUSEX",
    "_MOUSEY",
    "_NEWIMAGE",
    "_OFFSET",
    "_OPENCLIENT",
    "_OPENHOST",
    "_OS",
    "_PALETTECOLOR",
    "_PI",
    "_PIXELSIZE",
    "_R2D",
    "_R2G",
    "_READFILE",
    "_RED",
    "_RED32",
    "_RESIZE",
    "_RESIZEHEIGHT",
    "_RESIZEWIDTH",
    "_RGB",
    "_RGB32",
    "_RGBA",
    "_RGBA32",
    "_ROL",
    "_ROR",
    "_ROUND",
    "_SATURATION32",
    "_SCREENEXISTS",
    "_SCREENICON",
    "_SCREENX",
    "_SCREENY",
    "_SEC",
    "_SECH",
    "_SHA1$",
    "_SHA256$",
    "_SNDOPEN",
    "_SOURCE",
    "_STARTDIR",
    "_STARTDIR$",
    "_TITLE$",
    "_TRIM",
    "_TRIM$",
    "_TRUE",
    "_WIDTH",
    "_WINDOWHANDLE",
    "_WINDOWHASFOCUS",
]


def sanitize(name: str) -> str:
    ident = "K_"
    for ch in name:
        if ch.isalnum() or ch == "_":
            ident += ch
        elif ch == "$":
            ident += "_DOLLAR"
        elif ch == "%":
            ident += "_PERCENT"
        elif ch == "&":
            ident += "_AMPERSAND"
        elif ch == "!":
            ident += "_BANG"
        elif ch == "#":
            ident += "_HASH"
        else:
            ident += "_" + hex(ord(ch)).replace("0x", "") + "_"
    return ident


def extract_keywords(path: Path):
    text = path.read_text(encoding="utf-8")
    m = re.search(r"KeywordEntries\s*=\s*\{(.*?)\};\s*$", text, re.DOTALL | re.MULTILINE)
    if not m:
        raise RuntimeError("Could not find KeywordEntries array")
    body = m.group(1)
    return list(dict.fromkeys(
        mm.group(1) for mm in re.finditer(r'\{"([^"]+)",\s*TokenKind::', body)
    ))


def extract_builtins(path: Path):
    text = path.read_text(encoding="utf-8")
    names = []
    pattern = re.compile(
        r'(?:Add|AddString|AddLong|AddInteger|AddDouble|AddSingle|AddUnsignedLong|'
        r'AddInteger64|AddUnsignedInteger64|AddMem)\s*\(\s*"([^"]+)"'
    )
    for mm in pattern.finditer(text):
        names.append(mm.group(1))
    return names


def main():
    names = list(dict.fromkeys(extract_keywords(KEYWORDS_HPP) + extract_builtins(BUILTINS_HPP) + EXTRA_NAMES))
    if not names:
        raise RuntimeError("No keyword/builtin names extracted")

    lines = [
        "// QBX64 Compiler",
        "// Copyright (c) 2026 Samuel Gomes",
        "",
        "// AUTOGENERATED from src/compiler/keywords.hpp and src/compiler/builtins.hpp.",
        "// Run: python3 scripts/generate_keyword_constants.py",
        "#pragma once",
        "",
        "#include <string_view>",
        "",
        "namespace QBC {",
        "",
        "    // Named string constants for every keyword/metacommand/builtin name",
        "    // used by the compiler. Prefer these to raw string literals.",
        "    namespace Keyword {",
    ]
    for name in names:
        ident = sanitize(name)
        lit = name.replace("\\", "\\\\").replace('"', '\\"')
        lines.append(f'        inline constexpr std::string_view {ident} = "{lit}";')
    lines.extend([
        "    } // namespace Keyword",
        "",
        "} // namespace QBC",
        "",
    ])
    OUTPUT_HPP.write_text("\n".join(lines), encoding="utf-8")

    print(f"Generated {len(names)} keyword constants in {OUTPUT_HPP}")

    sorted_names = sorted(names, key=lambda n: (-len(n), n))
    patterns = []
    for name in sorted_names:
        ident = sanitize(name)
        escaped = re.escape(name)
        pattern = re.compile(r'(?<![A-Za-z0-9_])"' + escaped + '"(?![A-Za-z0-9_])')
        patterns.append((pattern, f"Keyword::{ident}"))

    for rel in TARGET_FILES:
        path = REPO / rel
        text = path.read_text(encoding="utf-8")
        original = text
        for pat, repl in patterns:
            text = pat.sub(repl, text)
        if text != original:
            path.write_text(text, encoding="utf-8")
            print(f"Updated {rel}")
        else:
            print(f"No changes in {rel}")


if __name__ == "__main__":
    main()
