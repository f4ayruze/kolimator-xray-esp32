"""
Pembuat Laporan Gaya Skripsi D4 Teknologi Rekayasa Elektromedik:
MAKALAH PERANCANGAN PROTOTIPE KOLIMATOR X-RAY OTOMATIS BERBASIS
MIKROKONTROLER ESP32 DAN ANTARMUKA WEBSITE MULTI-DEVICE

Aturan Keamanan (AGENTS.md):
- TIDAK menyentuh file .docx asli milik pengguna.
- Ditulis ke file baru terpisah di draft_ai/..._ai_draft.docx.
- Setiap komponen di BAB II mengikuti pola ketat:
  [1. Gambar Komponen] -> [2. Tabel Spesifikasi Komponen] -> [3. Penjelasan Lengkap]
- BAB III memuat rumus-rumus perhitungan teknis & statistik lengkap.
- BAB IV memuat tabel-tabel pengujian KOSONG siap isi (tanpa data fiktif).
"""
import pathlib
import docx
from docx.shared import Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_ALIGN_VERTICAL
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls, qn

ROOT = pathlib.Path(__file__).resolve().parent.parent
ASSETS = ROOT / "draft_ai" / "assets"
OUT_DOCX = ROOT / "draft_ai" / "Makalah_Perancangan_Prototipe_Kolimator_XRay_ESP32_ai_draft.docx"


def set_cell_bg(cell, hex_color):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = parse_xml(f'<w:shd {nsdecls("w")} w:val="clear" w:color="auto" w:fill="{hex_color}"/>')
    tcPr.append(shd)


def set_cell_margins(cell, top=90, bottom=90, left=130, right=130):
    tcPr = cell._tc.get_or_add_tcPr()
    tcMar = OxmlElement("w:tcMar")
    for m, val in [("top", top), ("bottom", bottom), ("left", left), ("right", right)]:
        node = OxmlElement(f"w:{m}")
        node.set(qn("w:w"), str(val))
        node.set(qn("w:type"), "dxa")
        tcMar.append(node)
    tcPr.append(tcMar)


def set_table_borders(table, border_color="94A3B8"):
    tblPr = table._tbl.tblPr
    borders = parse_xml(
        f'<w:tblBorders {nsdecls("w")}>'
        f'<w:top w:val="single" w:sz="8" w:space="0" w:color="1E3A5F"/>'
        f'<w:bottom w:val="single" w:sz="8" w:space="0" w:color="1E3A5F"/>'
        f'<w:left w:val="single" w:sz="4" w:space="0" w:color="{border_color}"/>'
        f'<w:right w:val="single" w:sz="4" w:space="0" w:color="{border_color}"/>'
        f'<w:insideH w:val="single" w:sz="4" w:space="0" w:color="{border_color}"/>'
        f'<w:insideV w:val="single" w:sz="4" w:space="0" w:color="{border_color}"/>'
        f"</w:tblBorders>"
    )
    tblPr.append(borders)


def add_page_number_footer(section):
    footer = section.footer
    p = footer.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run()
    run.font.name = "Times New Roman"
    run.font.size = Pt(11)
    fldChar1 = parse_xml(r'<w:fldChar %s w:fldCharType="begin"/>' % nsdecls("w"))
    instrText = parse_xml(r'<w:instrText %s xml:space="preserve"> PAGE </w:instrText>' % nsdecls("w"))
    fldChar2 = parse_xml(r'<w:fldChar %s w:fldCharType="separate"/>' % nsdecls("w"))
    fldChar3 = parse_xml(r'<w:fldChar %s w:fldCharType="end"/>' % nsdecls("w"))
    run._r.append(fldChar1)
    run._r.append(instrText)
    run._r.append(fldChar2)
    run._r.append(fldChar3)


def format_run(run, size=12, bold=False, italic=False, color=None, font_name="Times New Roman"):
    run.font.name = font_name
    run._element.rPr.rFonts.set(qn("w:eastAsia"), font_name)
    run.font.size = Pt(size)
    run.bold = bold
    run.italic = italic
    if color:
        run.font.color.rgb = RGBColor(*color)


def add_chapter_title(doc, bab_line, title_line, page_break=True):
    if page_break:
        doc.add_page_break()
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(14)
    p.paragraph_format.line_spacing = 1.5
    p.paragraph_format.keep_with_next = True
    r1 = p.add_run(bab_line + "\n" + title_line)
    format_run(r1, size=14, bold=True)
    return p


def add_subheading(doc, text, level=2):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.LEFT
    p.paragraph_format.space_before = Pt(12 if level == 2 else 8)
    p.paragraph_format.space_after = Pt(4)
    p.paragraph_format.line_spacing = 1.5
    p.paragraph_format.keep_with_next = True
    r = p.add_run(text)
    format_run(r, size=12, bold=True)
    return p


def add_body(doc, text, indent=True, bold_prefix=None):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    p.paragraph_format.line_spacing = 1.5
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(6)
    if indent:
        p.paragraph_format.first_line_indent = Cm(1.0)
    if bold_prefix:
        rb = p.add_run(bold_prefix)
        format_run(rb, size=12, bold=True)
    r = p.add_run(text)
    format_run(r, size=12)
    return p


def add_numbered_item(doc, num_str, text, bold_lead=None):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    p.paragraph_format.line_spacing = 1.5
    p.paragraph_format.left_indent = Cm(0.75)
    p.paragraph_format.first_line_indent = Cm(-0.75)
    p.paragraph_format.space_after = Pt(4)
    rn = p.add_run(f"{num_str}\t")
    format_run(rn, size=12, bold=bool(bold_lead))
    if bold_lead:
        rl = p.add_run(bold_lead + " ")
        format_run(rl, size=12, bold=True)
    rt = p.add_run(text)
    format_run(rt, size=12)
    return p


def add_figure(doc, img_filename, caption_text, width_cm=11.0):
    img_path = ASSETS / img_filename
    if not img_path.exists():
        img_path = ASSETS / "real_clean" / img_filename
    p_img = doc.add_paragraph()
    p_img.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_img.paragraph_format.space_before = Pt(8)
    p_img.paragraph_format.space_after = Pt(3)
    p_img.paragraph_format.keep_with_next = True
    run_img = p_img.add_run()
    run_img.add_picture(str(img_path), width=Cm(width_cm))

    p_cap = doc.add_paragraph()
    p_cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_cap.paragraph_format.space_before = Pt(0)
    p_cap.paragraph_format.space_after = Pt(10)
    p_cap.paragraph_format.line_spacing = 1.15
    # Pisahkan "Gambar X.Y" tebal dan isi keterangan
    parts = caption_text.split(" ", 2)
    if len(parts) >= 3 and parts[0] == "Gambar":
        r_lbl = p_cap.add_run(f"{parts[0]} {parts[1]} ")
        format_run(r_lbl, size=10.5, bold=True)
        r_txt = p_cap.add_run(parts[2])
        format_run(r_txt, size=10.5, italic=True)
    else:
        r_txt = p_cap.add_run(caption_text)
        format_run(r_txt, size=10.5, italic=True)


def add_academic_table(doc, caption_text, headers, rows, col_widths_cm, center_cols=None):
    center_cols = set(center_cols or [])
    p_cap = doc.add_paragraph()
    p_cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_cap.paragraph_format.space_before = Pt(8)
    p_cap.paragraph_format.space_after = Pt(4)
    p_cap.paragraph_format.line_spacing = 1.15
    p_cap.paragraph_format.keep_with_next = True

    parts = caption_text.split(" ", 2)
    if len(parts) >= 3 and parts[0] == "Tabel":
        r_lbl = p_cap.add_run(f"{parts[0]} {parts[1]} ")
        format_run(r_lbl, size=10.5, bold=True)
        r_txt = p_cap.add_run(parts[2])
        format_run(r_txt, size=10.5)
    else:
        r_txt = p_cap.add_run(caption_text)
        format_run(r_txt, size=10.5, bold=True)

    table = doc.add_table(rows=1 + len(rows), cols=len(headers))
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = False
    set_table_borders(table)

    # Header row
    hdr_row = table.rows[0]
    trPr = hdr_row._tr.get_or_add_trPr()
    trPr.append(parse_xml(f'<w:tblHeader {nsdecls("w")}/>'))
    trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))

    for j, h_text in enumerate(headers):
        cell = hdr_row.cells[j]
        cell.width = Cm(col_widths_cm[j])
        cell.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
        set_cell_bg(cell, "1E3A5F")
        set_cell_margins(cell, top=100, bottom=100, left=110, right=110)
        p = cell.paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER if (j in center_cols or len(headers) > 3) else WD_ALIGN_PARAGRAPH.LEFT
        p.paragraph_format.space_before = Pt(0)
        p.paragraph_format.space_after = Pt(0)
        p.paragraph_format.line_spacing = 1.15
        p.paragraph_format.keep_with_next = True
        r = p.add_run(h_text)
        format_run(r, size=10, bold=True, color=(255, 255, 255))

    # Data rows
    for i, r_data in enumerate(rows):
        row = table.rows[i + 1]
        r_trPr = row._tr.get_or_add_trPr()
        r_trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))
        bg = "F8FAFC" if (i % 2 == 1) else "FFFFFF"
        for j, val in enumerate(r_data):
            cell = row.cells[j]
            cell.width = Cm(col_widths_cm[j])
            cell.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
            set_cell_bg(cell, bg)
            set_cell_margins(cell, top=85, bottom=85, left=110, right=110)
            p = cell.paragraphs[0]
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER if (j in center_cols) else WD_ALIGN_PARAGRAPH.LEFT
            p.paragraph_format.space_before = Pt(0)
            p.paragraph_format.space_after = Pt(0)
            p.paragraph_format.line_spacing = 1.15
            r = p.add_run(val)
            is_bold_first = (len(headers) == 2 and j == 0)
            format_run(r, size=10, bold=is_bold_first)

    # Spasi kecil setelah tabel
    sp = doc.add_paragraph()
    sp.paragraph_format.space_before = Pt(0)
    sp.paragraph_format.space_after = Pt(6)
    return table


def add_formula_box(doc, formula_lines, eq_num, legend_items):
    table = doc.add_table(rows=1, cols=2)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = False
    tblPr = table._tbl.tblPr
    tblPr.append(
        parse_xml(
            f'<w:tblBorders {nsdecls("w")}>'
            f'<w:top w:val="single" w:sz="4" w:space="0" w:color="CBD5E1"/>'
            f'<w:bottom w:val="single" w:sz="4" w:space="0" w:color="CBD5E1"/>'
            f'<w:left w:val="single" w:sz="12" w:space="0" w:color="1E3A5F"/>'
            f'<w:right w:val="single" w:sz="4" w:space="0" w:color="CBD5E1"/>'
            f'<w:insideV w:val="none"/>'
            f"</w:tblBorders>"
        )
    )
    row = table.rows[0]
    row._tr.get_or_add_trPr().append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))

    c0, c1 = row.cells[0], row.cells[1]
    c0.width = Cm(12.3)
    c1.width = Cm(2.2)
    c0.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
    c1.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
    set_cell_bg(c0, "F8FAFC")
    set_cell_bg(c1, "F8FAFC")
    set_cell_margins(c0, top=110, bottom=110, left=160, right=100)
    set_cell_margins(c1, top=110, bottom=110, left=60, right=120)

    p0 = c0.paragraphs[0]
    p0.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p0.paragraph_format.line_spacing = 1.25
    p0.paragraph_format.space_after = Pt(0)
    for idx, fl in enumerate(formula_lines):
        if idx > 0:
            p0.add_run("\n")
        rf = p0.add_run(fl)
        format_run(rf, size=11, bold=True, font_name="Cambria Math")

    p1 = c1.paragraphs[0]
    p1.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    p1.paragraph_format.space_after = Pt(0)
    rn = p1.add_run(f"({eq_num})")
    format_run(rn, size=11, bold=True)

    if legend_items:
        pl = doc.add_paragraph()
        pl.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
        pl.paragraph_format.line_spacing = 1.35
        pl.paragraph_format.left_indent = Cm(0.5)
        pl.paragraph_format.space_before = Pt(3)
        pl.paragraph_format.space_after = Pt(8)
        rk = pl.add_run("Keterangan: ")
        format_run(rk, size=10.5, bold=True, italic=True)
        rt = pl.add_run("; ".join(legend_items) + ".")
        format_run(rt, size=10.5)


def add_toc_line(doc, left_txt, right_txt, bold=False, indent_cm=0.0):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(indent_cm)
    p.paragraph_format.space_before = Pt(2 if bold else 0)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.line_spacing = 1.35
    # Tab stop kanan dengan titik-titik (dot leader) pada posisi 14.5 cm
    tabs = p.paragraph_format.tab_stops
    tabs.add_tab_stop(Cm(14.5), WD_ALIGN_PARAGRAPH.RIGHT, docx.enum.text.WD_TAB_LEADER.DOTS)
    r1 = p.add_run(left_txt + "\t")
    format_run(r1, size=11.5, bold=bold)
    r2 = p.add_run(right_txt)
    format_run(r2, size=11.5, bold=bold)


def build_report():
    doc = docx.Document()

    # Pengaturan Halaman Sesuai Dokumen Asli & Standar Skripsi (Margin 4-4-3-3 cm)
    sec = doc.sections[0]
    sec.page_width = Cm(21.59)
    sec.page_height = Cm(27.94)
    sec.top_margin = Cm(4.0)
    sec.left_margin = Cm(4.0)
    sec.bottom_margin = Cm(3.0)
    sec.right_margin = Cm(3.0)
    sec.different_first_page_header_footer = True
    add_page_number_footer(sec)

    # Set default Normal style
    normal_style = doc.styles["Normal"]
    normal_style.font.name = "Times New Roman"
    normal_style.font.size = Pt(12)

    # ==========================================================================
    # HALAMAN SAMPUL (COVER) - MUAT RAPI 1 HALAMAN PENUH
    # ==========================================================================
    p_title = doc.add_paragraph()
    p_title.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_title.paragraph_format.space_before = Pt(4)
    p_title.paragraph_format.space_after = Pt(16)
    p_title.paragraph_format.line_spacing = 1.35
    rt = p_title.add_run(
        "MAKALAH PERANCANGAN PROTOTIPE KOLIMATOR\n"
        "X-RAY OTOMATIS BERBASIS MIKROKONTROLER ESP32\n"
        "DAN ANTARMUKA WEBSITE MULTI-DEVICE"
    )
    format_run(rt, size=14, bold=True)

    # Logo Kampus Asli
    p_logo = doc.add_paragraph()
    p_logo.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_logo.paragraph_format.space_before = Pt(6)
    p_logo.paragraph_format.space_after = Pt(18)
    p_logo.add_run().add_picture(str(ASSETS / "logo_univ.png"), width=Cm(4.9))

    # Penyusun
    p_oleh = doc.add_paragraph()
    p_oleh.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_oleh.paragraph_format.line_spacing = 1.4
    p_oleh.paragraph_format.space_after = Pt(14)
    r_o = p_oleh.add_run("Disusun Oleh :\n")
    format_run(r_o, size=12, bold=True)
    authors = [
        "Syuja’ Ridhwan Fairuz Zahran (1202405030)",
        "Isa Mu’afa Tsaqif Khuzaini (1202405032)",
        "Muhammad Zidan Ramadhan (....................)",
        "Taufiq Nur Pamuji (....................)",
    ]
    r_a = p_oleh.add_run("\n".join(authors))
    format_run(r_a, size=12, bold=True)

    # Dosen Pengampu
    p_dosen = doc.add_paragraph()
    p_dosen.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_dosen.paragraph_format.line_spacing = 1.4
    p_dosen.paragraph_format.space_before = Pt(8)
    p_dosen.paragraph_format.space_after = Pt(22)
    rd1 = p_dosen.add_run("Dosen Pengampu :\n")
    format_run(rd1, size=12, bold=True)
    rd2 = p_dosen.add_run("Nurdono, S.Tr.Kes")
    format_run(rd2, size=12, bold=True)

    # Institusi Bawah
    p_inst = doc.add_paragraph()
    p_inst.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_inst.paragraph_format.line_spacing = 1.35
    ri = p_inst.add_run(
        "PROGRAM STUDI\n"
        "D4 TEKNOLOGI REKAYASA ELEKTROMEDIK\n"
        "UNIVERSITAS MUHAMMADIYAH PKU SURAKARTA\n"
        "2026/2027"
    )
    format_run(ri, size=13.5, bold=True)

    # ==========================================================================
    # ABSTRAK (1 HALAMAN RAPI SPASI 1.15 STANDAR SKRIPSI, TANPA DATA FIKTIF)
    # ==========================================================================
    add_chapter_title(doc, "ABSTRAK", "PERANCANGAN PROTOTIPE KOLIMATOR X-RAY BERBASIS ESP32", page_break=True)

    p_ab1 = add_body(
        doc,
        "Pengendalian luas lapang penyinaran radiasi sinar-X merupakan syarat keselamatan mutlak pada pesawat "
        "radiologi diagnostik guna menerapkan prinsip ALARA (As Low As Reasonably Achievable) sesuai ketentuan "
        "BAPETEN dan standar IEC 60601-2-54. Kolimator berperan membatasi berkas radiasi primer sesuai ukuran "
        "anatomi objek sekaligus memproyeksikan cahaya optik penunjuk lapang penyinaran sebelum eksposi dilakukan. "
        "Laporan ini menyajikan perancangan prototipe kolimator X-Ray otomatis berskala laboratorium yang "
        "dikendalikan oleh mikrokontroler ESP32 (ESP32 DevKitC V4) dengan mekanisme empat daun penutup (shutter) "
        "kardus otomatis dan sistem kendali jarak jauh berbasis antarmuka website multi-device yang dapat diakses "
        "serentak melalui ponsel pintar (HP) maupun komputer jinjing (laptop).",
        indent=True,
    )
    p_ab1.paragraph_format.line_spacing = 1.15

    p_ab2 = add_body(
        doc,
        "Arsitektur perangkat keras dirancang dalam bentuk balok kolimator sorot samping yang menempatkan lampu "
        "LED putih atau lampu LED senter langsung di bagian dalam balok untuk menyorot lurus menuju lubang "
        "kolimator tanpa memerlukan cermin pemantul 45°. Pembatasan berkas cahaya digerakkan oleh empat unit "
        "motor servo 180° yang seluruhnya dipasang menghadap ke kanan pada rentang sudut penutupan 0° hingga 90° "
        "dengan tata letak berjarak berurutan (posisi 1 di bagian atas tepat di depan LED, posisi 2 di samping "
        "kanan dekat atas, posisi 3 di samping kiri, dan posisi 4 di bagian bawah dekat lubang keluar) guna "
        "mencegah benturan mekanis antar-daun kardus. Pengaturan bukaan dapat dilakukan secara ganda, baik secara "
        "manual melalui dua potensiometer analog pada kanal ADC1 12-bit ESP32 (GPIO 34 dan GPIO 35) maupun secara "
        "nirkabel melalui potensiometer virtual dan sakelar LED pada website. Dokumen ini turut menyusun "
        "persamaan matematis konversi sinyal serta instrumen tabel pengujian fisik yang siap digunakan pada "
        "tahap realisasi dan karakterisasi alat.",
        indent=True,
    )
    p_ab2.paragraph_format.line_spacing = 1.15

    p_kw = add_body(
        doc,
        "Kolimator X-Ray, Mikrokontroler ESP32, Motor Servo 180°, Lampu LED Putih Senter, Penutup Kardus Otomatis, Website Multi-Device.",
        indent=False,
        bold_prefix="Kata Kunci: ",
    )
    p_kw.paragraph_format.line_spacing = 1.15

    # ==========================================================================
    # DAFTAR ISI, DAFTAR GAMBAR, & DAFTAR TABEL
    # ==========================================================================
    add_chapter_title(doc, "DAFTAR ISI", "STRUKTUR DOKUMEN LAPORAN", page_break=True)
    toc_entries = [
        ("HALAMAN JUDUL", "1", True, 0.0),
        ("ABSTRAK", "2", True, 0.0),
        ("DAFTAR ISI", "3", True, 0.0),
        ("DAFTAR GAMBAR DAN DAFTAR TABEL", "5", True, 0.0),
        ("BAB I PENDAHULUAN", "7", True, 0.0),
        ("1.1 Latar Belakang", "7", False, 0.6),
        ("1.2 Rumusan Masalah", "8", False, 0.6),
        ("1.3 Tujuan Perancangan", "9", False, 0.6),
        ("1.4 Batasan Masalah", "9", False, 0.6),
        ("1.5 Manfaat Perancangan", "10", False, 0.6),
        ("BAB II TINJAUAN PUSTAKA DAN DESKRIPSI KOMPONEN", "11", True, 0.0),
        ("2.1 Box / Kotak Rangka Utama Kolimator", "11", False, 0.6),
        ("2.2 Kardus Bergelombang Daun Penutup (Shutter) Otomatis", "12", False, 0.6),
        ("2.3 Mikrokontroler ESP32 (ESP32 DevKit / ESP-WROOM-32)", "14", False, 0.6),
        ("2.4 Aktuator Motor Servo 180° (Empat Unit Menghadap Kanan)", "15", False, 0.6),
        ("2.5 Lampu LED Putih / Lampu LED Senter Indikator Lapang", "17", False, 0.6),
        ("2.6 Potensiometer Putar Analog Pengendali Manual Sumbu", "18", False, 0.6),
        ("2.7 Modul Konverter Step-Down Buck DC-DC dan Catu Daya", "19", False, 0.6),
        ("2.8 Antarmuka Website Kontrol dan Simulasi Multi-Device", "21", False, 0.6),
        ("BAB III METODOLOGI PERANCANGAN DAN RUMUS PERHITUNGAN", "23", True, 0.0),
        ("3.1 Diagram Blok dan Cara Kerja Sistem", "23", False, 0.6),
        ("3.2 Perancangan Mekanik Box dan Susunan Berjarak Servo 1–2–3–4", "24", False, 0.6),
        ("3.3 Perancangan Elektronik dan Skema Pengkabelan (Wiring)", "25", False, 0.6),
        ("3.4 Rumus-Rumus Perhitungan Teknis dan Pengolahan Data", "26", False, 0.6),
        ("BAB IV RANCANGAN PENGUJIAN DAN TABEL PENGAMBILAN DATA", "28", True, 0.0),
        ("4.1 Prosedur dan Instrumen Pengujian Fisik Alat", "28", False, 0.6),
        ("4.2 Pengujian Tegangan Potensiometer dan ADC 12-Bit ESP32", "28", False, 0.6),
        ("4.3 Pengujian Ketepatan Sudut Keempat Motor Servo (1–2–3–4)", "29", False, 0.6),
        ("4.4 Pengujian Dimensi Bukaan Daun Kardus pada Lubang Kolimator", "30", False, 0.6),
        ("4.5 Pengujian Proyeksi Optik Lampu LED Putih / Senter", "31", False, 0.6),
        ("4.6 Pengujian Respons Kendali Website Multi-Device & Catu Daya", "32", False, 0.6),
        ("BAB V PENUTUP", "35", True, 0.0),
        ("5.1 Kesimpulan Perancangan", "35", False, 0.6),
        ("5.2 Saran Pengembangan", "35", False, 0.6),
        ("DAFTAR PUSTAKA", "37", True, 0.0),
    ]
    for l_txt, r_txt, is_b, ind in toc_entries:
        add_toc_line(doc, l_txt, r_txt, bold=is_b, indent_cm=ind)

    add_chapter_title(doc, "DAFTAR GAMBAR DAN TABEL", "INSTRUMEN VISUAL DAN LEMBAR DATA", page_break=True)
    add_subheading(doc, "A. Daftar Gambar Komponen Fisik Asli dan Sistem")
    fig_list = [
        ("Gambar 2.1 Bentuk Fisik Asli Box Kotak Balok Rangka Utama Kolimator", "11"),
        ("Gambar 2.2 Bentuk Fisik Asli Material Kardus Bergelombang Daun Shutter", "12"),
        ("Gambar 2.3 Bentuk Fisik Asli Papan Mikrokontroler ESP32 DevKit", "14"),
        ("Gambar 2.4 Bentuk Fisik Asli Motor Servo 180° (TowerPro SG90)", "15"),
        ("Gambar 2.5 Bentuk Fisik Asli Lampu LED Putih dan Lampu LED Senter", "17"),
        ("Gambar 2.6 Bentuk Fisik Asli Komponen Potensiometer Putar Linear", "18"),
        ("Gambar 2.7 Bentuk Fisik Asli Modul DC-DC Step-Down Buck Converter LM2596", "19"),
        ("Gambar 2.8 Tampilan Nyata Antarmuka Website Kontrol Kolimator ESP32", "21"),
        ("Gambar 3.1 Diagram Blok Arsitektur Sistem Kolimator ESP32 Multi-Device", "23"),
        ("Gambar 3.2 Skema Pengkabelan (Wiring Diagram) Lengkap Sistem ESP32", "25"),
    ]
    for fl, pg in fig_list:
        add_toc_line(doc, fl, pg, bold=False, indent_cm=0.2)

    add_subheading(doc, "B. Daftar Tabel Spesifikasi dan Lembar Pengambilan Data")
    tbl_list = [
        ("Tabel 2.1 Spesifikasi Konstruksi Box Rangka Utama Rumah Kolimator", "11"),
        ("Tabel 2.2 Spesifikasi Daun Penutup (Shutter) Kardus Otomatis", "13"),
        ("Tabel 2.3 Spesifikasi Teknis dan Alokasi Pin Mikrokontroler ESP32", "14"),
        ("Tabel 2.4 Spesifikasi Motor Servo 180° dan Pemetaan Urutan Kerja 1–2–3–4", "16"),
        ("Tabel 2.5 Spesifikasi Lampu LED Putih / Senter dan Pengendali Optik", "17"),
        ("Tabel 2.6 Spesifikasi Potensiometer Putar Analog pada Kanal ADC1 ESP32", "18"),
        ("Tabel 2.7 Spesifikasi Modul Step-Down Buck Converter dan Catu Daya", "20"),
        ("Tabel 2.8 Spesifikasi Fitur Antarmuka Website Multi-Device (HP & Laptop)", "21"),
        ("Tabel 3.1 Rincian Tata Letak Berjarak Stasiun Mekanik 1–2–3–4", "24"),
        ("Tabel 3.2 Pemetaan Koneksi Pengkabelan Lengkap Antar-Komponen", "25"),
        ("Tabel 4.1 Lembar Pengujian Tegangan Potensiometer dan ADC 12-Bit (Kosong)", "29"),
        ("Tabel 4.2 Lembar Pengujian Sudut Gerak Keempat Motor Servo (Kosong)", "30"),
        ("Tabel 4.3A Lembar Pengujian Bukaan Kardus Sumbu Atas-Bawah (Kosong)", "30"),
        ("Tabel 4.3B Lembar Pengujian Bukaan Kardus Sumbu Kanan-Kiri (Kosong)", "31"),
        ("Tabel 4.4 Lembar Pengujian Proyeksi Cahaya Lampu LED Putih / Senter (Kosong)", "32"),
        ("Tabel 4.5 Lembar Pengujian Sinkronisasi Website Multi-Device (Kosong)", "33"),
        ("Tabel 4.6 Lembar Pengujian Stabilitas Tegangan Catu Daya (Kosong)", "33"),
    ]
    for tl, pg in tbl_list:
        add_toc_line(doc, tl, pg, bold=False, indent_cm=0.2)

    # ==========================================================================
    # BAB I: PENDAHULUAN
    # ==========================================================================
    add_chapter_title(doc, "BAB I", "PENDAHULUAN", page_break=True)

    add_subheading(doc, "1.1 Latar Belakang")
    add_body(
        doc,
        "Pesawat sinar-X diagnostik merupakan salah satu modalitas pencitraan medis paling fundamental di fasilitas "
        "pelayanan kesehatan untuk memvisualisasikan struktur anatomi internal tubuh manusia. Mengingat sinar-X "
        "termasuk ke dalam kelompok radiasi pengion yang memiliki potensi efek stokastik maupun deterministik "
        "terhadap jaringan biologis, pengoperasiannya wajib mematuhi prinsip proteksi radiasi ALARA (As Low As "
        "Reasonably Achievable) sebagaimana diatur dalam Peraturan Kepala BAPETEN Nomor 8 Tahun 2011. Salah satu "
        "instrumen mekanik-optik terpenting pada kepala tabung pesawat sinar-X (tube housing) untuk menegakkan "
        "prinsip tersebut adalah kolimator.",
    )
    add_body(
        doc,
        "Secara fungsional, kolimator bertugas membatasi luas lapang berkas radiasi primer (primary beam) agar "
        "hanya menyinari area klinis yang diperiksa (Region of Interest), sehingga dosis radiasi hambur pada "
        "jaringan sehat di sekitarnya dapat ditekan seminimal mungkin sekaligus meningkatkan kontras citra "
        "radiografi. Di samping bilah pembatas bidang penyinaran, kolimator dilengkapi sumber cahaya optik "
        "penunjuk lapang (light localizer) yang merepresentasikan ukuran serta titik pusat jatuhnya berkas "
        "sinar-X pada tubuh pasien sebelum penyinaran sesungguhnya dilakukan.",
    )
    add_body(
        doc,
        "Dalam kegiatan pendidikan vokasi dan praktikum mahasiswa D4 Teknologi Rekayasa Elektromedik, ketersediaan "
        "media pembelajaran prototipe kolimator otomatis yang mudah diamati mekanisme kerjanya, aman tanpa "
        "paparan radiasi, serta mengadopsi teknologi kendali modern berbasis Internet of Things (IoT) sangat "
        "dibutuhkan. Penggunaan mikrokontroler konvensional tanpa konektivitas nirkabel membatasi pengoperasian "
        "hanya pada tombol atau knop lokal di dekat alat. Sebaliknya, integrasi mikrokontroler ESP32 memungkinkan "
        "pengendalian bukaan kolimator dilakukan baik secara manual melalui potensiometer fisik maupun secara "
        "jarak jauh dan serentak melalui antarmuka website pada ponsel pintar (HP) dan laptop, yang relevan "
        "dengan konsep kendali ruang operator bebas paparan radiasi.",
    )
    add_body(
        doc,
        "Berdasarkan kebutuhan tersebut, dirancang sebuah prototipe kolimator X-Ray otomatis berbasis ESP32 "
        "menggunakan konstruksi balok kolimator sorot samping dengan empat daun penutup (shutter) kardus kedap "
        "cahaya dan sumber cahaya lampu LED putih atau lampu LED senter yang dipasang langsung di bagian dalam "
        "balok menyorot lurus menuju lubang keluar kolimator. Keempat aktuator motor servo dipasang menghadap "
        "ke kanan seluruhnya pada rentang penutupan 0° hingga 90° dengan susunan berjarak berurutan (posisi 1 "
        "atas di depan LED, posisi 2 samping kanan dekat atas, posisi 3 samping kiri, dan posisi 4 bawah dekat "
        "lubang) agar gerakan mekanik berlangsung bebas benturan dan mudah dipelajari.",
    )

    add_subheading(doc, "1.2 Rumusan Masalah")
    add_numbered_item(
        doc, "1.",
        "Bagaimana merancang konstruksi mekanik balok kolimator sorot samping dengan empat daun penutup kardus "
        "otomatis dan susunan berjarak empat motor servo menghadap kanan (urutan posisi 1–2–3–4) agar tidak "
        "terjadi benturan mekanis?",
    )
    add_numbered_item(
        doc, "2.",
        "Bagaimana mengintegrasikan mikrokontroler ESP32, dua potensiometer analog pada kanal ADC1 12-bit, serta "
        "lampu LED putih atau lampu LED senter sorot langsung untuk mengatur sudut penutupan kolimator pada "
        "rentang 0° hingga 90°?",
    )
    add_numbered_item(
        doc, "3.",
        "Bagaimana membangun antarmuka website kontrol dan visualisasi 3D/2D yang dapat diakses serta "
        "dikendalikan secara real-time lintas perangkat (HP dan laptop) sekaligus memuat deskripsi komponen "
        "pembelajaran?",
    )
    add_numbered_item(
        doc, "4.",
        "Bagaimana menyusun persamaan perhitungan matematis dan instrumen tabel pengujian fisik guna "
        "mengevaluasi akurasi sudut servo, linieritas bukaan daun kardus, proyeksi optik LED putih, dan respons "
        "kendali multi-device ketika realisasi perangkat keras selesai dilakukan?",
    )

    add_subheading(doc, "1.3 Tujuan Perancangan")
    add_numbered_item(
        doc, "1.",
        "Merancang bangun mekanisme prototipe kolimator X-Ray berbentuk balok sorot samping menggunakan empat "
        "daun penutup kardus otomatis yang digerakkan oleh empat motor servo menghadap kanan dengan tata letak "
        "berjarak urutan 1 (atas), 2 (kanan), 3 (kiri), dan 4 (bawah).",
    )
    add_numbered_item(
        doc, "2.",
        "Merealisasikan sistem kendali elektronik berbasis ESP32 yang memadukan masukan manual dua potensiometer "
        "analog (ADC1 GPIO 34 dan GPIO 35) serta pencahayaan lampu LED putih / LED senter langsung di dalam "
        "kolimator pada rentang sudut penutupan 0°–90°.",
    )
    add_numbered_item(
        doc, "3.",
        "Menghasilkan antarmuka website interaktif multi-device (HP dan laptop) yang menampilkan derajat "
        "penutupan horizontal dan vertikal, potensiometer virtual, kendali penekanan LED putih, visualisasi "
        "3D/2D, serta deskripsi setiap komponen alat.",
    )
    add_numbered_item(
        doc, "4.",
        "Menyediakan rumusan perhitungan teknis dan format tabel pengambilan data pengujian fisik yang "
        "terstandar untuk tahap karakterisasi prototipe nyata.",
    )

    add_subheading(doc, "1.4 Batasan Masalah")
    add_numbered_item(doc, "1.", "Prototipe merupakan simulator mekanik-optik pembelajaran laboratorium dan tidak menggunakan tabung pembangkit radiasi sinar-X pengion.")
    add_numbered_item(doc, "2.", "Bilah pembatas berkas disimulasikan menggunakan empat daun kardus tebal kedap cahaya (opaque) dengan rentang derajat penutupan 0° (terbuka penuh) hingga 90° (tertutup penuh).")
    add_numbered_item(doc, "3.", "Sumber cahaya indikator lapang menggunakan lampu LED putih terang atau lampu LED senter yang menyorot langsung secara horizontal dari bagian dalam balok menuju lubang kolimator tanpa cermin 45°.")
    add_numbered_item(doc, "4.", "Dokumen laporan tahap perancangan ini berfokus pada arsitektur sistem, pemodelan perangkat lunak, perumusan matematis, serta penyediaan tabel pengujian kosong yang akan diisi setelah perakitan fisik selesai.")

    add_subheading(doc, "1.5 Manfaat Perancangan")
    add_numbered_item(doc, "1.", "Bagi Mahasiswa: Menjadi media pembelajaran praktikum rekayasa radiologi dan mikrokontroler IoT untuk memahami prinsip kolimasi sinar-X, kinematika inversi servo, dan telemetri web.")
    add_numbered_item(doc, "2.", "Bagi Institusi Pendidikan: Menambah sarana peraga prototipe alat elektromedik berbasis ESP32 yang ekonomis, aman, dan dapat dipantau bersama melalui perangkat HP maupun laptop di kelas.")

    # ==========================================================================
    # BAB II: TINJAUAN PUSTAKA DAN DESKRIPSI KOMPONEN (100% FOTO FISIK ASLI!)
    # POLA KETAT USER: [1. GAMBAR ASLI] -> [2. TABEL KOMPONEN] -> [3. PENJELASAN]
    # ==========================================================================
    add_chapter_title(doc, "BAB II", "TINJAUAN PUSTAKA DAN DESKRIPSI KOMPONEN", page_break=True)

    # --- 2.1 BOX RANGKA UTAMA KOLIMATOR (FOTO ASLI) ---
    add_subheading(doc, "2.1 Box / Kotak Rangka Utama Kolimator")
    add_figure(
        doc,
        "real_box.jpg",
        "Gambar 2.1 Bentuk Fisik Asli Box Kotak Balok Sebagai Rangka Utama Rumah Kolimator",
        width_cm=9.4,
    )
    add_academic_table(
        doc,
        "Tabel 2.1 Spesifikasi Konstruksi Box Rangka Utama Rumah Kolimator",
        ["Parameter Konstruksi Box", "Spesifikasi Rancangan pada Prototipe"],
        [
            ["Bentuk Geometri Rangka", "Box berbentuk balok memanjang horizontal dengan arah sorot menyamping (kiri ke kanan)"],
            ["Material Rangka Box", "Kardus struktural tebal berlapis / kotak enclosure kedap pendaran cahaya luar"],
            ["Jendela Bukaan (Aperture)", "Lubang keluar persegi pada dinding samping kanan box (bukaan maksimum 100 × 100 mm)"],
            ["Ruang Kompartemen Dalam", "Memuat dudukan LED putih/senter di sisi kiri serta jalur 4 stasiun servo berjarak 1–2–3–4"],
            ["Fungsi Isolasi Optik", "Meredam kebocoran cahaya samping agar berkas optik hanya keluar terfokus lewat lubang kolimator"],
        ],
        [5.2, 9.3],
    )
    add_body(
        doc,
        "Pada pesawat sinar-X diagnostik, rumah kolimator (collimator housing) merupakan struktur pelindung yang "
        "terpasang di bawah jendela tabung sinar-X untuk menopang mekanisme bilah pembatas berkas sekaligus "
        "mengisolasi sistem pencahayaan optik internal. Menurut Bushberg et al. (2012), kekokohan dan kerapatan "
        "optik rumah kolimator sangat menentukan ketepatan kesebangunan antara proyeksi cahaya penunjuk lapang "
        "dan area penyinaran sesungguhnya.",
    )
    add_body(
        doc,
        "Dalam rancang bangun prototipe skala laboratorium ini, digunakan box berbentuk balok memanjang sebagai "
        "rangka utama rumah kolimator. Berbeda dengan orientasi gantung vertikal, box diposisikan menyorot secara "
        "horizontal dari sisi kiri ke sisi kanan sehingga susunan komponen internal—mulai dari lampu LED putih "
        "atau LED senter di ujung dalam hingga keempat stasiun motor servo dan lubang keluar kolimator—memiliki "
        "ruang jarak (space) yang leluasa, mudah dirakit, dan tidak memerlukan pencetakan 3D.",
    )

    # --- 2.2 KARDUS DAUN PENUTUP / SHUTTER OTOMATIS (FOTO ASLI) ---
    add_subheading(doc, "2.2 Kardus Bergelombang Sebagai Daun Penutup (Shutter) Kolimator Otomatis")
    add_figure(
        doc,
        "real_kardus.jpg",
        "Gambar 2.2 Bentuk Fisik Asli Material Kardus Bergelombang untuk Empat Daun Penutup (Shutter) Otomatis",
        width_cm=9.4,
    )
    add_academic_table(
        doc,
        "Tabel 2.2 Spesifikasi Daun Penutup (Shutter) Kardus Otomatis pada Prototipe Kolimator",
        ["Parameter Daun Penutup", "Spesifikasi Teknis & Fungsi pada Kolimator"],
        [
            ["Material Bilah Penutup", "Kardus bergelombang tebal (corrugated kraft cardboard) bersifat kedap cahaya (opaque)"],
            ["Jumlah Bilah Independen", "4 Daun penutup (Daun #1 Atas, Daun #2 Samping Kanan, Daun #3 Samping Kiri, Daun #4 Bawah)"],
            ["Urutan Posisi Berjarak", "Disusun berjarak 1 → 2 → 3 → 4 dari depan LED menuju lubang agar tidak saling berbenturan"],
            ["Rentang Operasional Bukaan", "0° penutupan (terbuka penuh 100 × 100 mm) hingga 90° penutupan (tertutup rapat 0 × 0 mm)"],
        ],
        [5.2, 9.3],
    )
    add_body(
        doc,
        "Daun penutup atau shutter blades pada kolimator pesawat sinar-X asli terbuat dari lempengan logam timbal "
        "(Pb) yang berfungsi menyerap foton radiasi primer di luar batas bidang klinis guna menegakkan prinsip "
        "proteksi radiasi ALARA (BAPETEN, 2011). Pada prototipe pembelajaran non-radiasi ini, keempat bilah "
        "pembatas tersebut direalisasikan menggunakan potongan lembaran kardus bergelombang tebal.",
    )
    add_body(
        doc,
        "Pemilihan material kardus tebal memberikan dua keunggulan fungsional: pertama, struktur serat berlapis "
        "pada kardus mampu memblokir pancaran cahaya tampak dari lampu LED putih/senter secara efektif sehingga "
        "menghasilkan batas tepi bayangan kolimasi yang kontras pada bidang layar; kedua, massa kardus yang "
        "sangat ringan menjaga beban momen inersia pada lengan motor servo tetap rendah sehingga pergerakan "
        "membuka dan menutup berlangsung responsif serta presisi.",
    )

    # --- 2.3 MIKROKONTROLER ESP32 (FOTO ASLI) ---
    add_subheading(doc, "2.3 Mikrokontroler ESP32 (ESP32 DevKit / ESP-WROOM-32)")
    add_figure(
        doc,
        "real_esp32.jpg",
        "Gambar 2.3 Bentuk Fisik Asli Papan Mikrokontroler ESP32 DevKit (Modul ESP-WROOM-32)",
        width_cm=10.2,
    )
    add_academic_table(
        doc,
        "Tabel 2.3 Spesifikasi Teknis dan Alokasi Pin Mikrokontroler ESP32 pada Prototipe Kolimator",
        ["Parameter / Pin ESP32", "Spesifikasi Teknis & Fungsi pada Rangkaian"],
        [
            ["Prosesor Inti & Kecepatan", "Xtensa Dual-Core 32-bit LX6 Microprocessor, frekuensi kerja hingga 240 MHz"],
            ["Memori Internal", "520 KB SRAM, 448 KB ROM, dan 4 MB Flash Memory (penyimpan firmware & HTML PROGMEM)"],
            ["Tegangan Operasi & Logika", "Tegangan masukan 5 V DC (via pin VIN/5V), tegangan logika I/O 3,3 V DC"],
            ["Resolusi ADC & Pin Potensio", "ADC 12-Bit (rentang nilai 0–4095) pada Kanal ADC1: GPIO 34 (Kanan-Kiri) & GPIO 35 (Atas-Bawah)"],
            ["Alokasi Pin PWM 4 Servo", "GPIO 21 (Servo #1 Atas), GPIO 19 (Servo #2 Kanan), GPIO 18 (Servo #3 Kiri), GPIO 22 (Servo #4 Bawah)"],
            ["Alokasi Pin LED & Tombol", "GPIO 26 (Output kendali Lampu LED Putih / Senter) dan GPIO 32 (Input tombol tekan fisik)"],
            ["Komunikasi Nirkabel", "Wi-Fi IEEE 802.11 b/g/n 2,4 GHz (Mode Station, SoftAP Hotspot 192.168.4.1, HTTP & MQTT)"],
        ],
        [5.0, 9.5],
    )
    add_body(
        doc,
        "ESP32 DevKit merupakan papan pengembangan mikrokontroler berbasis modul ESP-WROOM-32 buatan Espressif "
        "Systems yang memadukan mikroprosesor ganda 32-bit berkecepatan tinggi dengan konektivitas nirkabel Wi-Fi "
        "dan Bluetooth terintegrasi. Kapasitas memori Flash sebesar 4 MB memungkinkan seluruh halaman antarmuka "
        "website disimpan langsung di dalam cip (PROGMEM) sehingga ESP32 mampu bertindak sebagai peladen web "
        "mandiri tanpa ketergantungan pada komputer server eksternal.",
    )
    add_body(
        doc,
        "Dalam sistem kendali kolimator ini, ESP32 memanfaatkan pengubah analog-ke-digital (ADC) beresolusi 12-bit "
        "yang memetakan sinyal analog 0–3,3 V menjadi nilai cacah 0 hingga 4095 pada pin GPIO 34 dan GPIO 35 "
        "(kanal ADC1 yang tetap bekerja stabil saat radio Wi-Fi aktif). Secara bersamaan, periferal pengatur "
        "waktu perangkat keras ESP32 membangkitkan empat sinyal PWM 50 Hz presisi tinggi pada pin GPIO 18, "
        "GPIO 19, GPIO 21, dan GPIO 22 untuk mengemudikan keempat motor servo secara halus.",
    )

    # --- 2.4 MOTOR SERVO 180 DERAJAT (FOTO ASLI) ---
    add_subheading(doc, "2.4 Aktuator Motor Servo 180° (Konfigurasi Empat Unit Menghadap Kanan)")
    add_figure(
        doc,
        "real_servo.jpg",
        "Gambar 2.4 Bentuk Fisik Asli Motor Servo 180° (TowerPro SG90) beserta Lengan Horn dan Konektor PWM 3-Pin",
        width_cm=9.4,
    )
    add_academic_table(
        doc,
        "Tabel 2.4 Spesifikasi Teknis Motor Servo 180° dan Pemetaan Urutan Kerja Posisi 1–2–3–4",
        ["Parameter / Unit Servo", "Spesifikasi Teknis & Konfigurasi Gerak"],
        [
            ["Tipe & Tegangan Kerja", "Motor Servo Posisi DC 180° (SG90 / MG996R), tegangan suplai 4,8 V – 6,0 V DC (optimal 5,0 V)"],
            ["Kabel & Sinyal PWM", "3 Kabel (Oranye: Sinyal PWM 50 Hz 544–2400 µs | Merah: VCC +5V | Cokelat/Hitam: GND)"],
            ["Orientasi Pemasangan Fisik", "Keempat bodi motor servo dipasang seragam menghadap ke arah kanan (→)"],
            ["Servo #1 · Atas (GPIO 21)", "Stasiun 1 (depan LED) · Mode Sesuai Arah: bergerak 0° → 90° menutup kardus atas ke bawah"],
            ["Servo #2 · Kanan (GPIO 19)", "Stasiun 2 (dekat atas) · Mode Dibalik: bergerak 90° → 0° menutup kardus samping kanan ke tengah"],
            ["Servo #3 · Kiri (GPIO 18)", "Stasiun 3 (samping kiri) · Mode Sesuai Arah: bergerak 0° → 90° menutup kardus samping kiri ke tengah"],
            ["Servo #4 · Bawah (GPIO 22)", "Stasiun 4 (dekat lubang) · Mode Dibalik: bergerak 90° → 0° menutup kardus bawah naik ke atas"],
        ],
        [5.0, 9.5],
    )
    add_body(
        doc,
        "Motor servo 180° adalah aktuator putar berumpan-balik tertutup (closed-loop) yang mengintegrasikan motor "
        "DC, susunan roda gigi reduksi, potensiometer pendeteksi posisi poros, dan penguat kendali di dalam satu "
        "kemasan ringkas. Sudut perputaran lengan tuas (horn) ditentukan oleh durasi lebar pulsa logika HIGH "
        "sinyal PWM berfrekuensi 50 Hz (periode 20 ms), yakni dari lebar pulsa 544 µs untuk posisi 0° hingga "
        "2400 µs untuk posisi 180°.",
    )
    add_body(
        doc,
        "Pada prototipe kolimator ini, keempat unit motor servo dipasang menghadap ke kanan seluruhnya dengan "
        "rentang derajat penutupan kolimator 0° (terbuka penuh) hingga 90° (tertutup penuh). Agar sepasang daun "
        "kardus yang saling berhadapan bergerak simetris menuju tengah lubang, ESP32 menggerakkan satu servo "
        "sesuai arah (0° menuju 90° pada Servo #1 Atas dan Servo #3 Kiri) serta membalik arah gerak servo "
        "pasangannya secara matematis (90° menuju 0° pada Servo #2 Kanan dan Servo #4 Bawah).",
    )

    # --- 2.5 LAMPU LED PUTIH / LAMPU LED SENTER (FOTO ASLI) ---
    add_subheading(doc, "2.5 Lampu LED Putih / Lampu LED Senter Sebagai Indikator Lapang Penyinaran")
    add_figure(
        doc,
        "real_led_putih_senter.jpg",
        "Gambar 2.5 Bentuk Fisik Asli Komponen Lampu LED Putih (Kiri) dan Lampu LED Senter Reflektor (Kanan)",
        width_cm=11.4,
    )
    add_academic_table(
        doc,
        "Tabel 2.5 Spesifikasi Teknis Lampu LED Putih / Senter dan Konfigurasi Pengendali Optik",
        ["Parameter Optik & Elektrik", "Spesifikasi pada Prototipe Kolimator"],
        [
            ["Jenis Komponen Cahaya", "Lampu LED Putih Terang (High-Brightness White LED) / Modul Reflektor Lampu LED Senter"],
            ["Spektrum Warna Cahaya", "Putih Terang (Cool Daylight White, temperatur warna sekitar 6000 K – 6500 K)"],
            ["Konfigurasi Lintasan Optik", "Dipasang langsung di bagian dalam kiri box, menyorot lurus ke lubang tanpa cermin 45°"],
            ["Pin & Mode Pengendalian", "Pin GPIO 26 ESP32 (dikendalikan via tombol tekan fisik GPIO 32 maupun tombol pada Website)"],
            ["Fitur Penunda Waktu", "Mendukung mode nyala manual serta opsi pemadaman otomatis 30 detik (standar kolimator medis)"],
        ],
        [5.0, 9.5],
    )
    add_body(
        doc,
        "Sistem iluminasi optik pada kolimator sinar-X berfungsi memproyeksikan cahaya tampak yang merepresentasikan "
        "luas bidang radiasi pada permukaan objek sesuai persyaratan standar IEC 60601-2-54. Dalam prototipe ini "
        "digunakan sumber cahaya lampu LED putih atau lampu LED senter bereflektor yang menghasilkan berkas "
        "sorotan putih terarah dengan konsumsi daya rendah dan emisi panas minimal.",
    )
    add_body(
        doc,
        "Lampu LED putih / LED senter ditempatkan berdiri langsung di sisi kiri bagian dalam box kolimator dan "
        "diarahkan menyorot lurus menembus celah keempat daun kardus menuju lubang keluar tanpa menggunakan "
        "cermin pemantul 45°. Konfigurasi sorot langsung ini menghindari pelemahan intensitas cahaya maupun "
        "bayangan ganda, sehingga menghasilkan proyeksi lapang penyinaran berwarna putih terang dengan tepi "
        "pembatasan kardus yang tegas.",
    )

    # --- 2.6 POTENSIOMETER PUTAR ANALOG (FOTO ASLI) ---
    add_subheading(doc, "2.6 Potensiometer Putar Analog Sebagai Pengendali Manual Sumbu")
    add_figure(
        doc,
        "real_potensiometer.jpg",
        "Gambar 2.6 Bentuk Fisik Asli Komponen Potensiometer Putar Linear Tiga Terminal",
        width_cm=7.2,
    )
    add_academic_table(
        doc,
        "Tabel 2.6 Spesifikasi Teknis Potensiometer Putar Analog pada Prototipe Kolimator",
        ["Parameter Komponen", "Spesifikasi Teknis & Konfigurasi Input"],
        [
            ["Jenis & Nilai Resistansi", "Potensiometer Putar Karbon Tipe Linear (B10K / 10 kΩ), jumlah 2 unit"],
            ["Susunan Tiga Kaki Terminal", "Kaki 1: VCC (3,3 V ESP32) | Kaki 2 (Tengah/Wiper): Sinyal Analog ADC1 | Kaki 3: GND"],
            ["Rentang Tegangan Keluaran", "0,00 V DC (sudut penutupan 0°) hingga 3,30 V DC (sudut penutupan 90°)"],
            ["Alokasi Sumbu Kendali", "Potensiometer 1 (GPIO 35): Sumbu Atas–Bawah (#1 & #4) | Potensiometer 2 (GPIO 34): Sumbu Kanan–Kiri (#2 & #3)"],
            ["Pemrosesan Sinyal Digital", "Filter rata-rata 16 sampel (16x averaging) dan ambang deadband ±58 digit ADC 12-bit"],
        ],
        [5.0, 9.5],
    )
    add_body(
        doc,
        "Potensiometer putar linear adalah resistor variabel tiga terminal yang bekerja sebagai pembagi tegangan "
        "analog proporsional terhadap sudut putaran poros knop. Pada prototipe kolimator ini, dua unit "
        "potensiometer merepresentasikan dua knop pengatur bukaan manual pada panel kolimator pesawat sinar-X "
        "konvensional untuk mengatur sumbu Atas–Bawah dan sumbu Kanan–Kiri.",
    )
    add_body(
        doc,
        "Sinyal tegangan pada kaki tengah potensiometer dibaca oleh kanal ADC1 ESP32 melalui teknik perataan 16 "
        "sampel berturut-turut untuk mengeliminasi getaran (jitter) pada motor servo. Penerapan toleransi ambang "
        "perubahan (deadband) memungkinkan potensiometer fisik dan potensiometer virtual pada website bekerja "
        "secara bergantian tanpa saling mengganggu.",
    )

    # --- 2.7 MODUL STEP-DOWN & CATU DAYA (FOTO ASLI) ---
    add_subheading(doc, "2.7 Modul Konverter Step-Down Buck DC-DC dan Sistem Catu Daya")
    add_figure(
        doc,
        "real_stepdown.jpg",
        "Gambar 2.7 Bentuk Fisik Asli Modul Penurun Tegangan DC-DC Step-Down Buck Converter (LM2596)",
        width_cm=9.4,
    )
    add_academic_table(
        doc,
        "Tabel 2.7 Spesifikasi Modul Step-Down Buck Converter dan Distribusi Catu Daya Sistem",
        ["Parameter Catu Daya", "Spesifikasi Teknis & Fungsi Distribusi"],
        [
            ["Sumber Masukan Utama", "Adaptor Switching 12 V DC (dihubungkan ke terminal IN+ dan IN− modul step-down)"],
            ["Modul Penurun Tegangan", "DC-DC Step-Down Buck Converter berbasis IC LM2596 dengan potensiometer trimmer kalibrasi"],
            ["Tegangan Keluaran Stabil", "5,0 V DC teregulasi (terminal OUT+ dan OUT−) untuk rel daya 4 motor servo & pin VIN ESP32"],
            ["Kapasitas Arus & Efisiensi", "Arus kontinu hingga 2 A – 3 A, efisiensi konversi switching > 85%"],
            ["Konfigurasi Ground", "Common Ground (jalur negatif adaptor, step-down, keempat servo, dan GND ESP32 disatukan)"],
        ],
        [5.0, 9.5],
    )
    add_body(
        doc,
        "Modul DC-DC step-down buck converter (seperti seri LM2596) berfungsi menurunkan tegangan searah 12 V DC "
        "dari adaptor utama menjadi tegangan kerja 5,0 V DC berefisiensi tinggi. Penggunaan regulator switching "
        "ini sangat penting untuk menyuplai lonjakan arus awal ketika keempat motor servo bergerak secara "
        "serentak, sehingga tegangan logika pada papan ESP32 tetap stabil dan bebas dari gangguan brownout reset.",
    )

    # --- 2.8 ANTARMUKA WEBSITE MULTI-DEVICE (SCREENSHOT ASLI SISTEM) ---
    add_subheading(doc, "2.8 Antarmuka Website Kontrol dan Simulasi Multi-Device (HP & Laptop)")
    add_figure(
        doc,
        "fig_2_7_website_dashboard.png",
        "Gambar 2.8 Tampilan Nyata Antarmuka Website Kontrol Kolimator ESP32 dengan Simulasi 3D Sorot LED Putih",
        width_cm=13.2,
    )
    add_academic_table(
        doc,
        "Tabel 2.8 Spesifikasi Fitur Antarmuka Website dan Protokol Komunikasi Multi-Device",
        ["Komponen Antarmuka", "Deskripsi Fitur & Teknologi Implementasi"],
        [
            ["Teknologi Antarmuka Web", "HTML5, CSS3 Responsif, JavaScript ES6, SVG Mekanik, dan WebGL Three.js 3D"],
            ["Visualisasi Panel Kiri", "Simulasi 3D box sorot LED putih urutan servo 1–2–3–4, skema lubang, & katalog foto komponen asli"],
            ["Instrumen Panel Kanan", "Indikator derajat 0°–90° (Atas-Bawah & Kanan-Kiri), estimasi bukaan (mm), knop/slider, & tombol LED"],
            ["Dukungan Multi-Device", "Dapat diakses dan dikendalikan serentak dari HP (Android/iOS) dan Laptop lintas jaringan"],
            ["Jalur Komunikasi Data", "HTTP REST API & WebServer internal ESP32 (192.168.4.1), Server-Sent Events (SSE), & MQTT WebSocket"],
        ],
        [5.0, 9.5],
    )
    add_body(
        doc,
        "Antarmuka website menyajikan panel visualisasi kolimator di sisi kiri dan konsol pengendali derajat "
        "penutupan 0°–90° serta sakelar lampu LED putih di sisi kanan. Sistem ini mendukung akses multi-device "
        "melalui pemindaian kode QR maupun tautan jaringan sehingga pengaturan yang dilakukan dari layar HP "
        "akan tersinkronisasi secara real-time dengan tampilan pada layar laptop dan perangkat keras ESP32.",
    )

    # ==========================================================================
    # BAB III: METODOLOGI PERANCANGAN DAN RUMUS PERHITUNGAN
    # ==========================================================================
    add_chapter_title(doc, "BAB III", "METODOLOGI PERANCANGAN DAN RUMUS PERHITUNGAN", page_break=True)

    add_subheading(doc, "3.1 Diagram Blok dan Cara Kerja Sistem")
    add_figure(
        doc,
        "fig_3_1_blok_diagram.png",
        "Gambar 3.1 Diagram Blok Arsitektur Sistem Prototipe Kolimator X-Ray Berbasis ESP32 dan Website Multi-Device",
    )
    add_body(
        doc,
        "Berdasarkan Gambar 3.1, sistem prototipe kolimator X-Ray dibagi menjadi tiga bagian fungsional utama, "
        "yaitu blok masukan (input), blok pemroses utama (kontroler ESP32), dan blok keluaran (aktuator serta "
        "indikator optik). Blok masukan memiliki dua jalur kendali yang bekerja secara paralel dan saling "
        "tersinkronisasi: jalur kendali fisik berupa dua unit potensiometer analog untuk mengatur sudut sumbu "
        "Atas–Bawah (GPIO 35) dan Kanan–Kiri (GPIO 34) serta satu tombol tekan fisik (GPIO 32) untuk menguji "
        "penyalaan lampu LED; sedangkan jalur kendali nirkabel berasal dari antarmuka website yang diakses "
        "melalui perangkat HP maupun laptop.",
    )
    add_body(
        doc,
        "Mikrokontroler ESP32 memproses setiap masukan yang berubah terakhir (last-input priority), menghitung "
        "sudut penutupan target antara 0° sampai 90°, lalu menerapkan transformasi pembalikan sudut untuk "
        "pasangan servo yang berlawanan. Selanjutnya, ESP32 mengirimkan empat sinyal PWM 50 Hz ke Servo #1 "
        "(Atas), Servo #2 (Kanan), Servo #3 (Kiri), dan Servo #4 (Bawah) serta mengendalikan logika tegangan "
        "pada pin GPIO 26 untuk menyalakan atau memadamkan lampu LED putih/senter di dalam balok kolimator. "
        "Setiap perubahan status aktuator dikirimkan kembali oleh ESP32 dalam format JSON ke seluruh perangkat "
        "HP dan laptop yang sedang terhubung.",
    )

    add_subheading(doc, "3.2 Perancangan Mekanik Balok Kolimator dan Susunan Berjarak Servo 1–2–3–4")
    add_body(
        doc,
        "Berbeda dengan desain kolimator vertikal yang memakai cermin reflektor 45°, rancang bangun mekanik "
        "prototipe ini menggunakan balok memanjang yang menyorotkan berkas cahaya secara horizontal dari sisi "
        "kiri (bagian dalam tempat lampu LED putih/senter dipasang) menuju sisi kanan (dinding depan tempat "
        "lubang keluar kolimator berada). Untuk mencegah tumbukan mekanis antar-bilah kardus maupun antar-lengan "
        "servo yang seluruhnya menghadap ke kanan, keempat stasiun aktuator dipasang berurutan dengan celah "
        "ruang bebas (clearance space) sepanjang sumbu sorot sebagaimana dirinci pada Tabel 3.1.",
    )
    add_academic_table(
        doc,
        "Tabel 3.1 Rincian Tata Letak Berjarak Empat Stasiun Servo dan Daun Kardus (Urutan 1–2–3–4)",
        ["Urutan Stasiun", "Posisi di Dalam Balok", "Pin ESP32", "Orientasi & Arah Kerja", "Fungsi Penutupan Bidang"],
        [
            ["Stasiun #1", "Bagian Atas (Depan LED Putih)", "GPIO 21", "Menghadap Kanan · Sesuai (0°→90°)", "Menurunkan daun kardus atas ke tengah"],
            ["Stasiun #2", "Samping Kanan (Dekat Stasiun #1)", "GPIO 19", "Menghadap Kanan · Dibalik (90°→0°)", "Menggeser daun kardus kanan ke tengah"],
            ["Stasiun #3", "Samping Kiri (Berjarak dari #2)", "GPIO 18", "Menghadap Kanan · Sesuai (0°→90°)", "Menggeser daun kardus kiri ke tengah"],
            ["Stasiun #4", "Bagian Bawah (Dekat Lubang)", "GPIO 22", "Menghadap Kanan · Dibalik (90°→0°)", "Menaikkan daun kardus bawah ke atas"],
        ],
        [2.2, 3.4, 2.0, 3.5, 3.4],
        center_cols=[0, 2],
    )

    add_subheading(doc, "3.3 Perancangan Elektronik dan Skema Pengkabelan (Wiring Diagram)")
    add_figure(
        doc,
        "fig_3_2_wiring_esp32.png",
        "Gambar 3.2 Skema Pengkabelan (Wiring Diagram) Lengkap Sistem Kolimator X-Ray Berbasis ESP32",
    )
    add_academic_table(
        doc,
        "Tabel 3.2 Pemetaan Koneksi Pengkabelan Lengkap Antar-Komponen pada Prototipe Kolimator",
        ["Komponen Perangkat Keras", "Terminal Komponen", "Koneksi Tujuan (ESP32 / Catu Daya)", "Keterangan Jalur Sinyal"],
        [
            ["Potensiometer 1 (Atas–Bawah)", "VCC / SIG / GND", "Pin 3V3 / GPIO 35 / GND ESP32", "Input Analog ADC1_CH7 (0–3,3 V)"],
            ["Potensiometer 2 (Kanan–Kiri)", "VCC / SIG / GND", "Pin 3V3 / GPIO 34 / GND ESP32", "Input Analog ADC1_CH6 (0–3,3 V)"],
            ["Tombol Tekan Uji Fisik", "Kaki 1 / Kaki 2", "GPIO 32 / GND ESP32", "Input Digital Aktif-LOW (Pull-Up)"],
            ["Lampu LED Putih / Senter", "Anoda (+) / Katoda (-)", "GPIO 26 (via R220Ω / Driver) / GND", "Output Indikator Optik Kolimator"],
            ["Motor Servo #1 (Atas)", "PWM / V+ / GND", "GPIO 21 / Output +5V Step-Down / GND", "Sinyal PWM 50 Hz (Sesuai Arah)"],
            ["Motor Servo #2 (Kanan)", "PWM / V+ / GND", "GPIO 19 / Output +5V Step-Down / GND", "Sinyal PWM 50 Hz (Arah Dibalik)"],
            ["Motor Servo #3 (Kiri)", "PWM / V+ / GND", "GPIO 18 / Output +5V Step-Down / GND", "Sinyal PWM 50 Hz (Sesuai Arah)"],
            ["Motor Servo #4 (Bawah)", "PWM / V+ / GND", "GPIO 22 / Output +5V Step-Down / GND", "Sinyal PWM 50 Hz (Arah Dibalik)"],
            ["Step-Down Buck Converter", "IN± / OUT±", "Adaptor 12V DC / Rel +5V & Common GND", "Suplai Daya Utama Servo & ESP32"],
        ],
        [3.6, 2.8, 4.3, 3.8],
    )

    add_subheading(doc, "3.4 Rumus-Rumus Perhitungan Teknis dan Pengolahan Data Pengujian")
    add_body(
        doc,
        "Untuk keperluan karakterisasi dan pengisian tabel pengujian setelah prototipe fisik selesai dirakit, "
        "seluruh hubungan matematis antara besaran elektrik, sinyal digital ESP32, kinematika sudut keempat "
        "servo, dimensi bukaan kardus, hingga analisis galat pengukuran dirumuskan secara sistematis sebagai berikut:",
    )

    # Rumus 1: Pembagi Tegangan & ADC 12-bit
    add_subheading(doc, "1. Rumus Tegangan Potensiometer dan Kuantisasi ADC 12-Bit ESP32", level=3)
    add_formula_box(
        doc,
        [
            "V_out = V_ref × (R_putar / R_total)",
            "ADC = round( (V_out / 3,30) × 4095 )",
        ],
        "3.1 & 3.2",
        [
            "V_out = tegangan analog pada kaki tengah potensiometer (Volt)",
            "V_ref = tegangan referensi logika ESP32 (3,30 V)",
            "R_putar / R_total = fraksi posisi putaran potensiometer (0 sampai 1)",
            "ADC = nilai cacah digital 12-bit yang dibaca ESP32 (0 sampai 4095)",
        ],
    )

    # Rumus 2: Pemetaan Derajat Penutupan & Inversi Servo Menghadap Kanan
    add_subheading(doc, "2. Rumus Pemetaan Derajat Penutupan (0°–90°) dan Inversi Pasangan Servo Menghadap Kanan", level=3)
    add_formula_box(
        doc,
        [
            "θ = (ADC / 4095) × 90°",
            "θ_sesuai = θ     (untuk Servo #1 Atas & Servo #3 Kiri)",
            "θ_balik  = 90° − θ     (atau 180° − θ pada mode cermin, untuk Servo #2 Kanan & Servo #4 Bawah)",
        ],
        "3.3 – 3.5",
        [
            "θ = derajat penutupan kolimator pada sumbu terkait (0° buka penuh s.d. 90° tutup penuh)",
            "θ_sesuai = sudut perintah untuk servo berarah normal (°)",
            "θ_balik = sudut perintah untuk servo pasangan yang dibalik karena seluruh servo menghadap kanan (°)",
        ],
    )

    # Rumus 3: Lebar Pulsa PWM & Duty Cycle
    add_subheading(doc, "3. Rumus Lebar Pulsa PWM Mikrodetik dan Duty Cycle 50 Hz", level=3)
    add_formula_box(
        doc,
        [
            "t_PWM (µs) = 544 + (θ_servo / 180°) × (2400 − 544)",
            "Duty Cycle (%) = ( t_PWM (µs) / 20.000 µs ) × 100%",
        ],
        "3.6 & 3.7",
        [
            "t_PWM = durasi pulsa logika HIGH dalam satuan mikrodetik (rentang 544 µs hingga 2400 µs)",
            "θ_servo = sudut masing-masing servo (0° sampai 180°)",
            "20.000 µs = periode satu gelombang sinyal PWM frekuensi 50 Hz (20 ms)",
        ],
    )

    # Rumus 4: Lebar Bukaan Linier & Luas Lapang Penyinaran
    add_subheading(doc, "4. Rumus Target Lebar Bukaan Daun Kardus dan Luas Lapang Penyinaran", level=3)
    add_formula_box(
        doc,
        [
            "L_target (mm) = L_maks × ( 1 − (θ / 90°) )",
            "A_lapang (cm²) = ( L_H × L_V ) / 100",
        ],
        "3.8 & 3.9",
        [
            "L_target = target lebar bukaan celah antar-daun kardus pada suatu sumbu (mm)",
            "L_maks = lebar bukaan maksimum lubang kolimator saat θ = 0° (misal 100 mm, disesuaikan ukuran lubang fisik)",
            "L_H dan L_V = lebar bukaan terukur pada sumbu Kanan–Kiri dan sumbu Atas–Bawah (mm)",
            "A_lapang = luas bidang cahaya putih proyeksi kolimator (cm²)",
        ],
    )

    # Rumus 5: Pengolahan Statistik Galat, Akurasi, dan Standar Deviasi
    add_subheading(doc, "5. Rumus Pengolahan Data Pengujian (Rata-Rata, Persentase Galat, Akurasi, dan Standar Deviasi)", level=3)
    add_formula_box(
        doc,
        [
            "x̄ = (P_1 + P_2 + ... + P_n) / n",
            "Galat Mutlak (Δx) = | x̄ − x_target |",
            "%Error (%E) = ( | x̄ − x_target | / x_target ) × 100%",
            "Akurasi (%A) = 100% − %E",
            "s = √( Σ(P_i − x̄)² / (n − 1) )",
        ],
        "3.10 – 3.14",
        [
            "x̄ = nilai rata-rata dari n kali pengukuran berulang",
            "P_i = nilai pengukuran fisik ke-i (menggunakan multimeter, busur derajat, atau jangka sorong)",
            "x_target = nilai acuan/setpoint teoritis pada skala yang diuji (untuk titik x_target = 0, digunakan galat mutlak Δx dalam mm atau derajat agar tidak terjadi pembagian dengan nol)",
            "%E = persentase kesalahan (error) pengukuran (%)",
            "%A = tingkat akurasi alat (%)",
            "s = simpangan baku / standar deviasi sampel untuk menilai kepresisian pengulangan",
        ],
    )

    # ==========================================================================
    # BAB IV: RANCANGAN PENGUJIAN DAN TABEL PENGAMBILAN DATA (KOSONG SIAP ISI)
    # ==========================================================================
    add_chapter_title(doc, "BAB IV", "RANCANGAN PENGUJIAN DAN TABEL PENGAMBILAN DATA", page_break=True)

    add_subheading(doc, "4.1 Prosedur dan Instrumen Pengujian Fisik Alat")
    add_body(
        doc,
        "Mengingat prototipe perangkat keras fisik sedang berada pada tahap perakitan, bab ini menyajikan "
        "prosedur baku pengambilan data beserta lembar tabel pengujian kosong (blank data sheets) yang telah "
        "disesuaikan dengan persamaan pada Subbab 3.4. Seluruh kolom hasil pengukuran aktual sengaja dikosongkan "
        "agar dapat diisi secara langsung menggunakan data riil ketika pengujian fisik dilaksanakan, tanpa "
        "mencantumkan angka asumsi sebelum pengukuran.",
    )
    add_numbered_item(
        doc, "1.",
        "Multimeter Digital: Digunakan untuk mengukur tegangan keluaran kaki wiper potensiometer (0–3,30 V) "
        "serta menguji kestabilan tegangan catu daya 12 V DC dan keluaran step-down 5,0 V DC.",
        bold_lead="Instrumen Uji Kelistrikan —",
    )
    add_numbered_item(
        doc, "2.",
        "Busur Derajat & Jangka Sorong Digital / Mistar Milimeter: Digunakan untuk mengukur sudut putar aktual "
        "lengan keempat motor servo (#1 Atas, #2 Kanan, #3 Kiri, #4 Bawah) serta lebar celah bukaan keempat "
        "daun penutup kardus pada lubang keluar kolimator sebanyak tiga kali pengulangan (P1, P2, P3).",
        bold_lead="Instrumen Uji Mekanik —",
    )
    add_numbered_item(
        doc, "3.",
        "Layar Proyeksi Berpetak, Pita Ukur Jarak (SID), & Lux Meter (atau aplikasi sensor cahaya terkalibrasi): "
        "Digunakan untuk mengevaluasi ukuran bidang sorot lampu LED putih / LED senter, tingkat iluminasi, dan "
        "ketajaman batas bayangan daun kardus pada jarak tertentu.",
        bold_lead="Instrumen Uji Optik —",
    )

    # --- 4.2 TABEL UJI POTENSIOMETER & ADC ---
    add_subheading(doc, "4.2 Pengujian Tegangan Potensiometer dan Pembacaan Nilai ADC 12-Bit ESP32")
    add_body(
        doc,
        "Pengujian dilakukan dengan mengatur sudut target penutupan dari 0° hingga 90° (interval 15°), kemudian "
        "mencatat tegangan terukur pada pin GPIO 34 serta GPIO 35 menggunakan multimeter dan membandingkannya "
        "terhadap pembacaan nilai ADC 12-bit pada Serial Monitor ESP32 menggunakan Persamaan (3.1), (3.2), dan (3.12).",
    )
    add_academic_table(
        doc,
        "Tabel 4.1 Lembar Pengambilan Data Pengujian Tegangan Potensiometer dan Nilai ADC 12-Bit ESP32",
        [
            "No",
            "Sudut Target θ (°)",
            "V_teori (V)",
            "ADC_teori (12-Bit)",
            "V_ukur Potensio (V)",
            "ADC_ukur Serial",
            "Galat ADC (%E)",
        ],
        [
            ["1", "0° (Buka Penuh)", "0,00", "0", "............", "............", "........ %"],
            ["2", "15°", "0,55", "683", "............", "............", "........ %"],
            ["3", "30°", "1,10", "1365", "............", "............", "........ %"],
            ["4", "45° (Setengah)", "1,65", "2048", "............", "............", "........ %"],
            ["5", "60°", "2,20", "2730", "............", "............", "........ %"],
            ["6", "75°", "2,75", "3413", "............", "............", "........ %"],
            ["7", "90° (Tutup Penuh)", "3,30", "4095", "............", "............", "........ %"],
            ["", "Rata-Rata Galat", "-", "-", "-", "-", "........ %"],
        ],
        [1.0, 2.7, 1.9, 2.2, 2.3, 2.3, 2.1],
        center_cols=[0, 1, 2, 3, 4, 5, 6],
    )

    # --- 4.3 TABEL UJI SUDUT 4 MOTOR SERVO ---
    add_subheading(doc, "4.3 Pengujian Ketepatan Sudut Keempat Motor Servo Menghadap Kanan (Urutan 1–2–3–4)")
    add_body(
        doc,
        "Pengujian ini bertujuan memverifikasi kesesuaian sudut putar fisik keempat servo yang menghadap ke kanan "
        "terhadap rumus sudut sesuai arah (Persamaan 3.4 untuk Servo #1 Atas dan Servo #3 Kiri) serta rumus "
        "sudut dibalik (Persamaan 3.5 untuk Servo #2 Kanan dan Servo #4 Bawah) beserta lebar pulsa teoritisnya "
        "(Persamaan 3.6).",
    )
    add_academic_table(
        doc,
        "Tabel 4.2 Lembar Pengambilan Data Sudut Aktual Keempat Motor Servo (Urutan 1–2–3–4)",
        [
            "θ Tutup (°)",
            "Target Sesuai / Balik (°)",
            "Pulsa PWM Sesuai / Balik (µs)",
            "Ukur #1 Atas (°)",
            "Ukur #2 Kanan (°)",
            "Ukur #3 Kiri (°)",
            "Ukur #4 Bawah (°)",
            "Galat Rata² (°)",
        ],
        [
            ["0°", "0° / 90°", "544 / 1472", "........", "........", "........", "........", "........"],
            ["15°", "15° / 75°", "699 / 1317", "........", "........", "........", "........", "........"],
            ["30°", "30° / 60°", "853 / 1163", "........", "........", "........", "........", "........"],
            ["45°", "45° / 45°", "1008 / 1008", "........", "........", "........", "........", "........"],
            ["60°", "60° / 30°", "1163 / 853", "........", "........", "........", "........", "........"],
            ["75°", "75° / 15°", "1317 / 699", "........", "........", "........", "........", "........"],
            ["90°", "90° / 0°", "1472 / 544", "........", "........", "........", "........", "........"],
        ],
        [1.4, 2.2, 2.5, 1.7, 1.7, 1.7, 1.7, 1.6],
        center_cols=[0, 1, 2, 3, 4, 5, 6, 7],
    )

    # --- 4.4 TABEL UJI DIMENSI BUKAAN DAUN KARDUS ---
    add_subheading(doc, "4.4 Pengujian Dimensi Bukaan Daun Penutup Kardus pada Lubang Kolimator")
    add_body(
        doc,
        "Lebar celah antar-daun kardus diukur pada lubang keluar kolimator menggunakan jangka sorong digital "
        "sebanyak tiga kali pengulangan (P1, P2, P3) pada setiap titik sudut uji. Nilai rata-rata (x̄), standar "
        "deviasi (s), persentase galat (%E), dan akurasi (%A) dihitung menggunakan Persamaan (3.8) dan "
        "(3.10)–(3.14). Catatan: kolom Target L_target pada tabel di bawah mengacu pada bukaan maksimum rancangan "
        "L_maks = 100,0 mm (apabila ukuran lubang fisik balok yang dibuat berbeda, hitung ulang L_target dengan "
        "Persamaan 3.8).",
    )

    bukaan_rows = [
        ["0°", "100,0", "........", "........", "........", "........", "........", "........ %", "........ %"],
        ["15°", "83,3", "........", "........", "........", "........", "........", "........ %", "........ %"],
        ["30°", "66,7", "........", "........", "........", "........", "........", "........ %", "........ %"],
        ["45°", "50,0", "........", "........", "........", "........", "........", "........ %", "........ %"],
        ["60°", "33,3", "........", "........", "........", "........", "........", "........ %", "........ %"],
        ["75°", "16,7", "........", "........", "........", "........", "........", "........ %", "........ %"],
        ["90°", "0,0*", "........", "........", "........", "........", "........", "Δ=.... mm", "-"],
    ]
    bukaan_headers = ["θ (°)", "Target (mm)", "Ukur P1 (mm)", "Ukur P2 (mm)", "Ukur P3 (mm)", "Rata² x̄ (mm)", "Std Dev (s)", "Galat (%E)", "Akurasi (%A)"]
    bukaan_widths = [1.2, 1.7, 1.6, 1.6, 1.6, 1.7, 1.6, 1.8, 1.7]

    add_academic_table(
        doc,
        "Tabel 4.3A Lembar Pengambilan Data Bukaan Daun Kardus Sumbu Atas–Bawah (Servo #1 Atas & Servo #4 Bawah)",
        bukaan_headers,
        bukaan_rows,
        bukaan_widths,
        center_cols=list(range(9)),
    )
    add_academic_table(
        doc,
        "Tabel 4.3B Lembar Pengambilan Data Bukaan Daun Kardus Sumbu Kanan–Kiri (Servo #2 Kanan & Servo #3 Kiri)",
        bukaan_headers,
        bukaan_rows,
        bukaan_widths,
        center_cols=list(range(9)),
    )

    # --- 4.5 TABEL UJI PROYEKSI OPTIK LAMPU LED PUTIH / SENTER ---
    add_subheading(doc, "4.5 Pengujian Proyeksi Optik Lampu LED Putih / Senter")
    add_body(
        doc,
        "Pengujian optik dilakukan dengan menyalakan lampu LED putih / LED senter di dalam balok dan mengarahkan "
        "sorotan lubang keluar kolimator ke bidang layar datar pada beberapa variasi jarak sumber-ke-layar "
        "(Source-to-Image Distance / SID) untuk mengamati ukuran bidang proyeksi cahaya putih, luas lapang "
        "(Persamaan 3.9), tingkat iluminasi (Lux), serta ketajaman garis batas bayangan keempat daun kardus.",
    )
    add_academic_table(
        doc,
        "Tabel 4.4 Lembar Pengambilan Data Proyeksi Cahaya Lampu LED Putih / Senter pada Variasi Jarak dan Sudut",
        [
            "No",
            "Jarak Layar / SID (cm)",
            "Set Sudut θ_V × θ_H",
            "Ukuran Sorot Putih L_H × L_V (mm)",
            "Luas Lapang A (cm²)",
            "Iluminasi (Lux)",
            "Ketajaman Tepi Bayangan Kardus*",
        ],
        [
            ["1", "50 cm", "0° × 0° (Buka)", "........ × ........", "............", "............", "Tajam / Cukup / Kabur"],
            ["2", "50 cm", "45° × 45° (Setengah)", "........ × ........", "............", "............", "Tajam / Cukup / Kabur"],
            ["3", "75 cm", "0° × 0° (Buka)", "........ × ........", "............", "............", "Tajam / Cukup / Kabur"],
            ["4", "75 cm", "45° × 45° (Setengah)", "........ × ........", "............", "............", "Tajam / Cukup / Kabur"],
            ["5", "100 cm", "0° × 0° (Buka)", "........ × ........", "............", "............", "Tajam / Cukup / Kabur"],
            ["6", "100 cm", "45° × 45° (Setengah)", "........ × ........", "............", "............", "Tajam / Cukup / Kabur"],
            ["7", "100 cm", "90° × 90° (Tutup)", "........ × ........", "............", "............", "Tertutup Rapat / Bocor"],
        ],
        [0.9, 2.0, 2.2, 2.5, 1.9, 2.1, 2.9],
        center_cols=[0, 1, 2, 3, 4, 5, 6],
    )

    # --- 4.6 TABEL UJI WEBSITE MULTI-DEVICE & CATU DAYA ---
    add_subheading(doc, "4.6 Pengujian Respons Kendali Website Multi-Device (HP & Laptop) dan Stabilitas Catu Daya")
    add_body(
        doc,
        "Tabel 4.5 digunakan untuk menguji sinkronisasi dua arah ketika kolimator dikendalikan secara bergantian "
        "dari perangkat HP, perangkat laptop, maupun potensiometer fisik pada ESP32. Selanjutnya, Tabel 4.6 "
        "digunakan untuk memverifikasi kestabilan tegangan catu daya 12 V DC dan step-down 5,0 V DC pada berbagai "
        "kondisi pembebanan.",
    )
    add_academic_table(
        doc,
        "Tabel 4.5 Lembar Pengujian Fungsional dan Sinkronisasi Antarmuka Website Multi-Device (HP & Laptop)",
        [
            "No",
            "Skenario Aksi Pengendalian",
            "Tampilan di Layar HP",
            "Tampilan di Layar Laptop",
            "Respon Fisik ESP32",
            "Waktu Tunda (ms)",
            "Status (Berhasil / Gagal)",
        ],
        [
            ["1", "Geser slider Atas–Bawah & Kanan–Kiri dari HP", "............", "............", "............", "........ ms", "................"],
            ["2", "Tekan tombol LED Putih (ON/OFF) dari HP", "............", "............", "............", "........ ms", "................"],
            ["3", "Putar knop potensiometer virtual dari Laptop", "............", "............", "............", "........ ms", "................"],
            ["4", "Tekan tombol LED Putih (ON/OFF) dari Laptop", "............", "............", "............", "........ ms", "................"],
            ["5", "Putar potensiometer fisik (GPIO 34 & 35)", "............", "............", "............", "........ ms", "................"],
            ["6", "Tekan tombol uji fisik LED (GPIO 32)", "............", "............", "............", "........ ms", "................"],
        ],
        [0.9, 3.3, 2.0, 2.0, 2.3, 1.8, 2.2],
        center_cols=[0, 2, 3, 4, 5, 6],
    )

    add_academic_table(
        doc,
        "Tabel 4.6 Lembar Pengujian Stabilitas Tegangan Catu Daya pada Variasi Kondisi Beban",
        [
            "No",
            "Kondisi Pembebanan Sistem",
            "V_in Adaptor (Target 12,0 V)",
            "V_out Step-Down (Target 5,0 V)",
            "Pin 3V3 ESP32 (Target 3,3 V)",
            "Kondisi ESP32 (Stabil / Reset)",
        ],
        [
            ["1", "Standby (Servo diam, LED Putih OFF)", ".......... V", ".......... V", ".......... V", "...................."],
            ["2", "Lampu LED Putih / Senter Menyala (ON)", ".......... V", ".......... V", ".......... V", "...................."],
            ["3", "2 Servo Bergerak Serentak (1 Sumbu)", ".......... V", ".......... V", ".......... V", "...................."],
            ["4", "4 Servo Bergerak Serentak + LED Putih ON", ".......... V", ".......... V", ".......... V", "...................."],
        ],
        [0.9, 4.1, 2.3, 2.4, 2.3, 2.5],
        center_cols=[0, 2, 3, 4, 5],
    )

    # ==========================================================================
    # BAB V: PENUTUP
    # ==========================================================================
    add_chapter_title(doc, "BAB V", "PENUTUP", page_break=True)

    add_subheading(doc, "5.1 Kesimpulan Perancangan")
    add_numbered_item(
        doc, "1.",
        "Arsitektur prototipe kolimator X-Ray otomatis berbasis mikrokontroler ESP32 telah berhasil dirancang "
        "menggunakan mekanisme balok sorot samping dengan lampu LED putih / LED senter yang menyorot lurus "
        "langsung dari bagian dalam menuju lubang keluar kolimator tanpa memerlukan cermin pantul 45°.",
    )
    add_numbered_item(
        doc, "2.",
        "Konfigurasi empat unit motor servo yang seluruhnya menghadap ke kanan pada rentang sudut penutupan "
        "0°–90° dapat bekerja secara simetris melalui penerapan algoritma pasangan sudut sesuai arah (θ) dan "
        "sudut dibalik (90° − θ) dengan susunan mekanik berjarak urutan 1 (atas di depan LED), 2 (samping kanan "
        "dekat atas), 3 (samping kiri), dan 4 (bawah dekat lubang kolimator).",
    )
    add_numbered_item(
        doc, "3.",
        "Antarmuka website interaktif yang dirancang mampu memvisualisasikan model kolimator 3D/2D, menyajikan "
        "deskripsi setiap komponen, serta mendukung pengendalian derajat bukaan dan penyalaan lampu LED putih "
        "secara sinkron lintas perangkat (HP dan laptop) berdampingan dengan dua potensiometer analog pada kanal "
        "ADC1 ESP32 (GPIO 34 dan GPIO 35).",
    )
    add_numbered_item(
        doc, "4.",
        "Instrumen pengujian fisik dan rumusan perhitungan matematis telah disiapkan secara lengkap pada Bab III "
        "dan Bab IV; hasil karakterisasi kuantitatif (akurasi sudut, kepresisian bukaan dalam milimeter, dan "
        "iluminasi optik) akan ditetapkan setelah pengambilan data pada perangkat keras fisik selesai dilakukan.",
    )

    add_subheading(doc, "5.2 Saran Pengembangan")
    add_numbered_item(
        doc, "1.",
        "Pada saat perakitan fisik, disarankan menggunakan kardus berlapis ganda atau melapisi sisi dalam balok "
        "dengan warna hitam doff (matte) agar tidak terjadi pantulan cahaya liar dari lampu LED putih senter.",
    )
    add_numbered_item(
        doc, "2.",
        "Pastikan kapasitas arus modul step-down 5 V DC minimal sebesar 2 A – 3 A dengan pengkabelan common ground "
        "yang kuat agar pergerakan serentak keempat motor servo berjalan mulus tanpa penurunan tegangan.",
    )
    add_numbered_item(
        doc, "3.",
        "Pengembangan selanjutnya dapat menambahkan garis silang (crosshair) tipis pada jendela lubang keluar "
        "kolimator serta sensor jarak ultrasonik/laser guna menampilkan jarak SID secara otomatis pada website.",
    )

    # ==========================================================================
    # DAFTAR PUSTAKA
    # ==========================================================================
    add_chapter_title(doc, "DAFTAR PUSTAKA", "REFERENSI ILMIAH DAN STANDAR TEKNIS", page_break=True)

    refs = [
        "Aprilia, D. (2022). Rancang Bangun Simulasi Kolimator Otomatis pada Pesawat Sinar-X. Karya Tulis Ilmiah / Skripsi, Universitas Widya Husada Semarang.",
        "BAPETEN. (2011). Peraturan Kepala Badan Pengawas Tenaga Nuklir Nomor 8 Tahun 2011 tentang Keselamatan Radiasi dalam Penggunaan Pesawat Sinar-X Radiologi Diagnostik dan Intervensional. Jakarta: Badan Pengawas Tenaga Nuklir.",
        "Bushberg, J. T., Seibert, J. A., Leidholdt, E. M., & Boone, J. M. (2012). The Essential Physics of Medical Imaging (3rd ed.). Philadelphia: Lippincott Williams & Wilkins.",
        "Espressif Systems. (2023). ESP32 Series Datasheet & Technical Reference Manual (Dual-Core 32-Bit LX6 Microprocessor, ADC1/ADC2, & LEDC PWM Controller). Shanghai: Espressif Systems.",
        "International Electrotechnical Commission. (2018). IEC 60601-2-54: Medical Electrical Equipment – Part 2-54: Particular Requirements for the Basic Safety and Essential Performance of X-Ray Equipment for Radiography and Radioscopy. Geneva: IEC.",
    ]
    for ref in refs:
        p = doc.add_paragraph()
        p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
        p.paragraph_format.line_spacing = 1.5
        p.paragraph_format.left_indent = Cm(1.0)
        p.paragraph_format.first_line_indent = Cm(-1.0)
        p.paragraph_format.space_after = Pt(6)
        r = p.add_run(ref)
        format_run(r, size=12)

    OUT_DOCX.parent.mkdir(parents=True, exist_ok=True)
    doc.save(str(OUT_DOCX))
    print("SUCCESSFULLY BUILT REPORT:", OUT_DOCX, f"({OUT_DOCX.stat().st_size} bytes)")


if __name__ == "__main__":
    build_report()
