#!/usr/bin/env python3
"""Apply the two required Word styles to the generated report."""

from __future__ import annotations

import os
import sys
from pathlib import Path
from xml.etree import ElementTree as ET
from zipfile import ZIP_DEFLATED, ZipFile


WORD_NS = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
W = f"{{{WORD_NS}}}"
ET.register_namespace("w", WORD_NS)


def child(parent: ET.Element, name: str) -> ET.Element:
    found = parent.find(f"{W}{name}")
    return found if found is not None else ET.SubElement(parent, f"{W}{name}")


def apply_styles(styles_xml: bytes) -> bytes:
    root = ET.fromstring(styles_xml)

    heading = root.find(f".//{W}style[@{W}styleId='Heading1']")
    if heading is None:
        raise ValueError("Heading1 style was not found")
    paragraph_properties = child(heading, "pPr")
    if paragraph_properties.find(f"{W}pageBreakBefore") is None:
        ET.SubElement(paragraph_properties, f"{W}pageBreakBefore")

    table = root.find(f".//{W}style[@{W}styleId='Table']")
    if table is None:
        raise ValueError("Table style was not found")
    table_properties = child(table, "tblPr")
    existing = table_properties.find(f"{W}tblBorders")
    if existing is not None:
        table_properties.remove(existing)
    borders = ET.SubElement(table_properties, f"{W}tblBorders")
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        border = ET.SubElement(borders, f"{W}{edge}")
        border.set(f"{W}val", "single")
        border.set(f"{W}sz", "6")
        border.set(f"{W}space", "0")
        border.set(f"{W}color", "000000")

    return ET.tostring(root, encoding="utf-8", xml_declaration=True)


def style_document(path: Path) -> None:
    temporary = path.with_suffix(".styled.docx")
    with ZipFile(path, "r") as source, ZipFile(temporary, "w", ZIP_DEFLATED) as target:
        for entry in source.infolist():
            data = source.read(entry.filename)
            if entry.filename == "word/styles.xml":
                data = apply_styles(data)
            target.writestr(entry, data)
    os.replace(temporary, path)


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: style_docx.py REPORT.docx", file=sys.stderr)
        return 2
    path = Path(sys.argv[1])
    if not path.is_file():
        print(f"report not found: {path}", file=sys.stderr)
        return 2
    style_document(path)
    print(f"Applied page breaks and table borders to {path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
