"""Build the lab report DOCX from the checked Markdown draft and supplied template."""

from __future__ import annotations

import re
import shutil
from pathlib import Path

from docx import Document
from docx.enum.table import WD_CELL_VERTICAL_ALIGNMENT
from docx.enum.style import WD_STYLE_TYPE
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor


ROOT = Path(__file__).resolve().parent.parent
TEMPLATE = ROOT / "实验4-多线程程序设计_2026秋.docx"
MARKDOWN = ROOT / "docs" / "实验报告草稿.md"
OUTPUT = ROOT / "docs" / "实验四_多线程程序设计_实验报告.docx"


def set_cell_text(cell, value: str) -> None:
    paragraph = cell.paragraphs[0]
    if paragraph.runs:
        paragraph.runs[0].text = value
        for run in paragraph.runs[1:]:
            run.text = ""
    else:
        paragraph.add_run(value)


def set_east_asian_font(run, name: str) -> None:
    run.font.name = name
    rpr = run._element.get_or_add_rPr()
    fonts = rpr.rFonts
    if fonts is None:
        fonts = OxmlElement("w:rFonts")
        rpr.insert(0, fonts)
    fonts.set(qn("w:eastAsia"), name)


def add_inline(paragraph, text: str, *, base_size: float = 10.5) -> None:
    token_re = re.compile(r"(\*\*.+?\*\*|`[^`]+`)")
    last = 0
    for match in token_re.finditer(text):
        if match.start() > last:
            run = paragraph.add_run(text[last:match.start()])
            set_east_asian_font(run, "宋体")
            run.font.size = Pt(base_size)
        token = match.group(0)
        if token.startswith("**"):
            run = paragraph.add_run(token[2:-2])
            run.bold = True
            set_east_asian_font(run, "宋体")
            run.font.size = Pt(base_size)
        else:
            run = paragraph.add_run(token[1:-1])
            set_east_asian_font(run, "Consolas")
            run.font.size = Pt(base_size - 0.5)
            run.font.color.rgb = RGBColor(55, 74, 82)
        last = match.end()
    if last < len(text):
        run = paragraph.add_run(text[last:])
        set_east_asian_font(run, "宋体")
        run.font.size = Pt(base_size)


def add_code_block(document, lines: list[str]) -> None:
    for index, line in enumerate(lines):
        paragraph = document.add_paragraph()
        paragraph.paragraph_format.left_indent = Inches(0.12)
        paragraph.paragraph_format.right_indent = Inches(0.08)
        paragraph.paragraph_format.space_before = Pt(0)
        paragraph.paragraph_format.space_after = Pt(0)
        paragraph.paragraph_format.line_spacing = 1.0
        paragraph.paragraph_format.keep_with_next = index < len(lines) - 1
        ppr = paragraph._p.get_or_add_pPr()
        shade = OxmlElement("w:shd")
        shade.set(qn("w:fill"), "F2F4F5")
        ppr.append(shade)
        run = paragraph.add_run(line if line else " ")
        set_east_asian_font(run, "Consolas")
        run.font.size = Pt(8.5)
        run.font.color.rgb = RGBColor(35, 45, 50)


def parse_table_row(line: str) -> list[str]:
    return [cell.strip() for cell in line.strip().strip("|").split("|")]


def is_table_separator(line: str) -> bool:
    cells = parse_table_row(line)
    return bool(cells) and all(re.fullmatch(r":?-{3,}:?", cell.replace(" ", "")) for cell in cells)


def shade_cell(cell, fill: str) -> None:
    tcpr = cell._tc.get_or_add_tcPr()
    shade = OxmlElement("w:shd")
    shade.set(qn("w:fill"), fill)
    tcpr.append(shade)


def ensure_heading_styles(document) -> None:
    for name, size in (("Heading 1", 14), ("Heading 2", 11.5)):
        try:
            style = document.styles[name]
        except KeyError:
            style = document.styles.add_style(name, WD_STYLE_TYPE.PARAGRAPH)
            style.base_style = document.styles["Normal"]
        style.font.name = "黑体"
        style.font.size = Pt(size)
        style.font.bold = True
        style.font.color.rgb = RGBColor(31, 78, 95)
        style._element.rPr.rFonts.set(qn("w:eastAsia"), "黑体")
        style.paragraph_format.space_before = Pt(10 if size > 12 else 6)
        style.paragraph_format.space_after = Pt(4)
        style.paragraph_format.keep_with_next = True


def add_numbering(document, *, ordered: bool) -> int:
    numbering = document.part.numbering_part.element
    existing_abs = [int(x.get(qn("w:abstractNumId")))
                    for x in numbering.findall(qn("w:abstractNum"))]
    existing_num = [int(x.get(qn("w:numId")))
                    for x in numbering.findall(qn("w:num"))]
    abstract_id = max(existing_abs, default=-1) + 1
    num_id = max(existing_num, default=0) + 1

    abstract = OxmlElement("w:abstractNum")
    abstract.set(qn("w:abstractNumId"), str(abstract_id))
    multi = OxmlElement("w:multiLevelType")
    multi.set(qn("w:val"), "singleLevel")
    abstract.append(multi)
    level = OxmlElement("w:lvl")
    level.set(qn("w:ilvl"), "0")
    start = OxmlElement("w:start")
    start.set(qn("w:val"), "1")
    level.append(start)
    fmt = OxmlElement("w:numFmt")
    fmt.set(qn("w:val"), "decimal" if ordered else "bullet")
    level.append(fmt)
    text = OxmlElement("w:lvlText")
    text.set(qn("w:val"), "%1." if ordered else "•")
    level.append(text)
    justification = OxmlElement("w:lvlJc")
    justification.set(qn("w:val"), "left")
    level.append(justification)
    ppr = OxmlElement("w:pPr")
    tabs = OxmlElement("w:tabs")
    tab = OxmlElement("w:tab")
    tab.set(qn("w:val"), "num")
    tab.set(qn("w:pos"), "540")
    tabs.append(tab)
    ppr.append(tabs)
    indent = OxmlElement("w:ind")
    indent.set(qn("w:left"), "540")
    indent.set(qn("w:hanging"), "270")
    ppr.append(indent)
    level.append(ppr)
    abstract.append(level)
    numbering.append(abstract)

    num = OxmlElement("w:num")
    num.set(qn("w:numId"), str(num_id))
    abstract_ref = OxmlElement("w:abstractNumId")
    abstract_ref.set(qn("w:val"), str(abstract_id))
    num.append(abstract_ref)
    numbering.append(num)
    return num_id


def add_list_paragraph(document, text: str, num_id: int) -> None:
    paragraph = document.add_paragraph()
    paragraph.paragraph_format.space_after = Pt(3)
    ppr = paragraph._p.get_or_add_pPr()
    numpr = OxmlElement("w:numPr")
    ilvl = OxmlElement("w:ilvl")
    ilvl.set(qn("w:val"), "0")
    numid = OxmlElement("w:numId")
    numid.set(qn("w:val"), str(num_id))
    numpr.append(ilvl)
    numpr.append(numid)
    ppr.append(numpr)
    add_inline(paragraph, text)


def add_markdown_table(document, rows: list[list[str]]) -> None:
    if not rows:
        return
    table = document.add_table(rows=1, cols=len(rows[0]))
    table.style = "Table Grid"
    table.autofit = True
    for row_index, values in enumerate(rows):
        cells = table.rows[0].cells if row_index == 0 else table.add_row().cells
        for col_index, value in enumerate(values):
            cell = cells[col_index]
            cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
            paragraph = cell.paragraphs[0]
            paragraph.paragraph_format.space_after = Pt(1)
            paragraph.paragraph_format.space_before = Pt(1)
            if row_index == 0:
                shade_cell(cell, "DCE6F1")
            add_inline(paragraph, value, base_size=9)
            if row_index == 0:
                for run in paragraph.runs:
                    run.bold = True
        trpr = table.rows[row_index]._tr.get_or_add_trPr()
        cant_split = OxmlElement("w:cantSplit")
        trpr.append(cant_split)
    header = OxmlElement("w:tblHeader")
    header.set(qn("w:val"), "true")
    table.rows[0]._tr.get_or_add_trPr().append(header)
    spacer = document.add_paragraph()
    spacer.paragraph_format.space_after = Pt(1)
    spacer.paragraph_format.space_before = Pt(0)


def add_report_body(document, markdown: str) -> None:
    ensure_heading_styles(document)
    bullet_num_id = add_numbering(document, ordered=False)
    ordered_num_id = add_numbering(document, ordered=True)
    lines = markdown.splitlines()
    try:
        start = lines.index("## 实验步骤及结果")
    except ValueError as exc:
        raise RuntimeError("报告草稿缺少‘实验步骤及结果’主标题") from exc
    lines = lines[start:]

    i = 0
    while i < len(lines):
        raw = lines[i]
        line = raw.strip()
        if not line:
            i += 1
            continue
        if line.startswith("```"):
            code_lines: list[str] = []
            i += 1
            while i < len(lines) and not lines[i].strip().startswith("```"):
                code_lines.append(lines[i].rstrip())
                i += 1
            add_code_block(document, code_lines)
            i += 1
            continue
        if line.startswith("|"):
            raw_rows: list[str] = []
            while i < len(lines) and lines[i].strip().startswith("|"):
                if not is_table_separator(lines[i].strip()):
                    raw_rows.append(lines[i].strip())
                i += 1
            add_markdown_table(document, [parse_table_row(row) for row in raw_rows])
            continue
        if line.startswith("# ") or line.startswith("## ") or line.startswith("### "):
            level = len(line) - len(line.lstrip("#"))
            title = line[level:].strip()
            if title == "实验步骤及结果":
                style = "Heading 1"
            elif level <= 2:
                style = "Heading 1"
            else:
                style = "Heading 2"
            paragraph = document.add_paragraph(style=style)
            paragraph.paragraph_format.keep_with_next = True
            run = paragraph.add_run(title)
            set_east_asian_font(run, "黑体")
            run.bold = True
            run.font.color.rgb = RGBColor(31, 78, 95)
            run.font.size = Pt(14 if style == "Heading 1" else 11.5)
            i += 1
            continue
        if line.startswith("> "):
            paragraph = document.add_paragraph()
            paragraph.paragraph_format.left_indent = Inches(0.16)
            paragraph.paragraph_format.right_indent = Inches(0.12)
            paragraph.paragraph_format.space_before = Pt(3)
            paragraph.paragraph_format.space_after = Pt(6)
            paragraph.paragraph_format.keep_together = True
            ppr = paragraph._p.get_or_add_pPr()
            shade = OxmlElement("w:shd")
            shade.set(qn("w:fill"), "F4F6F7")
            ppr.append(shade)
            add_inline(paragraph, line[2:])
            i += 1
            continue
        if line.startswith("- "):
            add_list_paragraph(document, line[2:], bullet_num_id)
            i += 1
            continue
        numbered = re.match(r"^(\d+)\.\s+(.*)$", line)
        if numbered:
            add_list_paragraph(document, numbered.group(2), ordered_num_id)
            i += 1
            continue

        paragraph = document.add_paragraph()
        paragraph.paragraph_format.space_after = Pt(5)
        paragraph.paragraph_format.line_spacing = 1.08
        add_inline(paragraph, line)
        i += 1


def main() -> None:
    if not TEMPLATE.is_file() or not MARKDOWN.is_file():
        raise SystemExit("模板或 Markdown 报告草稿不存在")

    document = Document(str(TEMPLATE))
    if len(document.tables) != 1 or len(document.tables[0].rows) < 5:
        raise SystemExit("模板表格结构与已核对的模板不一致")

    if len(document.paragraphs) > 1:
        title = document.paragraphs[1]
        if title.runs:
            title.runs[0].text = "实验报告"
            for run in title.runs[1:]:
                run.text = ""

    for paragraph in document.paragraphs:
        for run in paragraph.runs:
            run.text = run.text.replace("2024年秋季", "2026年秋季")

    metadata = document.tables[0]
    set_cell_text(metadata.cell(0, 5), "四")
    set_cell_text(metadata.cell(1, 1), "（待填写）")
    set_cell_text(metadata.cell(1, 3), "（待填写）")
    set_cell_text(metadata.cell(1, 5), "（待填写）")
    set_cell_text(metadata.cell(2, 1), "Windows 64位，本地 Qt 环境")
    set_cell_text(metadata.cell(2, 3), "2026-12-08")
    set_cell_text(metadata.cell(2, 5), "（待填写）")

    # Keep the supplied cover and metadata rows; remove only the instruction/sample-image row.
    metadata._tbl.remove(metadata.rows[4]._tr)

    markdown = MARKDOWN.read_text(encoding="utf-8")
    add_report_body(document, markdown)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    document.save(str(OUTPUT))
    print(f"Wrote {OUTPUT}")


if __name__ == "__main__":
    main()
