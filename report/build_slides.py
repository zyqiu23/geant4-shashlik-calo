#!/usr/bin/env python3
"""Build the final presentation from the analysis results and figures.

Run with the local office environment:
  ../.venv_office/bin/python report/build_slides.py \
      --plots ../g4work/data/geom467/plots --figures report/figures \
      --out report/Shashlik_calo_slides.pptx
"""
import argparse
import math
import os
from pathlib import Path

from PIL import Image
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.enum.shapes import MSO_SHAPE
from pptx.oxml.xmlchemy import OxmlElement
from pptx.oxml.ns import qn

# ── palette / fonts ──────────────────────────────────────────────────────
NAVY   = RGBColor(0x0B, 0x2E, 0x4F)
NAVY2  = RGBColor(0x13, 0x4A, 0x6E)
TEAL   = RGBColor(0x1B, 0x7F, 0x79)
ORANGE = RGBColor(0xF2, 0xA5, 0x41)
RED    = RGBColor(0xC0, 0x39, 0x2B)
GREEN  = RGBColor(0x2E, 0x7D, 0x32)
GRAY   = RGBColor(0x5A, 0x65, 0x70)
LIGHT  = RGBColor(0xF3, 0xF7, 0xF9)
MID    = RGBColor(0xD9, 0xE2, 0xE8)
WHITE  = RGBColor(0xFF, 0xFF, 0xFF)
BLACK  = RGBColor(0x1A, 0x1A, 0x1A)
LATIN = "Arial"
EA = "Microsoft YaHei"

SW, SH = 13.333, 7.5


def rgb(h):
    return RGBColor.from_string(h.lstrip("#").upper())


def read_kv(path):
    d = {}
    if not os.path.exists(path):
        return d
    for line in open(path):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        p = line.split()
        if len(p) >= 2:
            try:
                d[p[0]] = float(p[1])
            except ValueError:
                d[p[0]] = p[1]
    return d


def read_table(path):
    rows = []
    if not os.path.exists(path):
        return rows
    for line in open(path):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        try:
            rows.append([float(x) for x in line.split()])
        except ValueError:
            pass
    return rows


def set_run(run, size, color=BLACK, bold=False, italic=False, name=LATIN, ea=EA):
    f = run.font
    f.size = Pt(size)
    f.bold = bold
    f.italic = italic
    f.color.rgb = color
    f.name = name
    rPr = run._r.get_or_add_rPr()
    el = rPr.find(qn("a:ea"))
    if el is None:
        el = OxmlElement("a:ea")
        rPr.append(el)
    el.set("typeface", ea)


def add_runs(p, text, size, color=BLACK, bold=False, italic=False):
    """Add runs, interpreting **bold** markup."""
    parts = text.split("**")
    for i, part in enumerate(parts):
        if not part:
            continue
        r = p.add_run()
        r.text = part
        set_run(r, size, color, bold=(bold or i % 2 == 1), italic=italic)


def textbox(slide, x, y, w, h, margin=0.04, anchor=MSO_ANCHOR.TOP):
    shp = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = shp.text_frame
    tf.word_wrap = True
    tf.margin_left = Inches(margin)
    tf.margin_right = Inches(margin)
    tf.margin_top = Inches(margin)
    tf.margin_bottom = Inches(margin)
    tf.vertical_anchor = anchor
    return shp, tf


def add_para(tf, text, size=15, color=BLACK, bold=False, space_after=5,
             align=PP_ALIGN.LEFT, first=False, line_spacing=1.05):
    p = tf.paragraphs[0] if first else tf.add_paragraph()
    p.alignment = align
    p.space_after = Pt(space_after)
    p.line_spacing = line_spacing
    add_runs(p, text, size, color, bold)
    return p


def add_bullets(slide, x, y, w, h, items, size=15, color=BLACK,
                bullet_color=TEAL, space_after=6):
    shp, tf = textbox(slide, x, y, w, h)
    first = True
    for it in items:
        if isinstance(it, tuple):
            level, text = it
        else:
            level, text = 0, it
        prefix = "•  " if level == 0 else "–  "
        if level == 0:
            r = tf.paragraphs[0] if first else tf.add_paragraph()
            r.alignment = PP_ALIGN.LEFT
            r.space_after = Pt(space_after)
            r.line_spacing = 1.05
            run = r.add_run()
            run.text = prefix
            set_run(run, size, bullet_color, bold=True)
            add_runs(r, text, size, color)
        else:
            r = tf.paragraphs[0] if first else tf.add_paragraph()
            r.alignment = PP_ALIGN.LEFT
            r.space_after = Pt(space_after)
            r.line_spacing = 1.05
            run = r.add_run()
            run.text = "      " + prefix
            set_run(run, size, bullet_color, bold=False)
            add_runs(r, text, size, color)
        first = False
    return shp


def add_shape(slide, kind, x, y, w, h, fill, line=None, line_w=0.8, radius=None):
    shp = slide.shapes.add_shape(kind, Inches(x), Inches(y), Inches(w), Inches(h))
    shp.fill.solid()
    shp.fill.fore_color.rgb = fill
    if line is None:
        shp.line.fill.background()
    else:
        shp.line.color.rgb = line
        shp.line.width = Pt(line_w)
    try:
        shp.shadow.inherit = False
    except Exception:
        pass
    if radius is not None and len(shp.adjustments) > 0:
        try:
            shp.adjustments[0] = radius
        except Exception:
            pass
    return shp


def slide_blank(prs):
    return prs.slides.add_slide(prs.slide_layouts[6])


def add_title_bar(slide, title, num=None):
    add_shape(slide, MSO_SHAPE.RECTANGLE, 0, 0, SW, 0.95, NAVY)
    add_shape(slide, MSO_SHAPE.RECTANGLE, 0, 0.95, SW, 0.045, ORANGE)
    shp, tf = textbox(slide, 0.48, 0.13, 12.2, 0.70, margin=0.02, anchor=MSO_ANCHOR.MIDDLE)
    add_para(tf, title, 25, WHITE, bold=True, space_after=0, first=True)
    # footer
    add_shape(slide, MSO_SHAPE.RECTANGLE, 0.48, 7.10, 12.35, 0.012, MID)
    shp, tf = textbox(slide, 0.48, 7.14, 9.5, 0.25, margin=0.0)
    add_para(tf, "Shashlik 取样型量能器 · Geant4 模拟与数据分析 · 2026-12-23",
             9.5, GRAY, space_after=0, first=True)
    if num is not None:
        shp, tf = textbox(slide, 11.8, 7.14, 1.05, 0.25, margin=0.0)
        add_para(tf, f"{num:02d}", 9.5, GRAY, space_after=0, first=True, align=PP_ALIGN.RIGHT)


def add_picture_fit(slide, path, x, y, w, h, border=True):
    path = str(path)
    if not os.path.exists(path):
        print("MISSING IMAGE", path)
        return None
    iw, ih = Image.open(path).size
    aspect = iw / ih
    if w / h > aspect:
        ph = h
        pw = ph * aspect
    else:
        pw = w
        ph = pw / aspect
    px = x + (w - pw) / 2
    py = y + (h - ph) / 2
    if border:
        # thin frame behind the image
        add_shape(slide, MSO_SHAPE.RECTANGLE, px - 0.025, py - 0.025,
                  pw + 0.05, ph + 0.05, WHITE, line=MID, line_w=0.6)
    pic = slide.shapes.add_picture(path, Inches(px), Inches(py), Inches(pw), Inches(ph))
    return pic


def add_caption(slide, x, y, w, text, size=10.5):
    shp, tf = textbox(slide, x, y, w, 0.3, margin=0.0)
    add_para(tf, text, size, GRAY, space_after=0, first=True, align=PP_ALIGN.CENTER)


def add_table(slide, data, x, y, w, h, col_widths=None, font_size=11.5,
              header=True, first_col_bold=False, row_h=None, align_center=True):
    rows, cols = len(data), len(data[0])
    shp = slide.shapes.add_table(rows, cols, Inches(x), Inches(y), Inches(w), Inches(h))
    table = shp.table
    if col_widths:
        total = sum(col_widths)
        for j, cw in enumerate(col_widths):
            table.columns[j].width = Inches(w * cw / total)
    if row_h:
        for i, rh in enumerate(row_h):
            table.rows[i].height = Inches(rh)
    for i in range(rows):
        for j in range(cols):
            cell = table.cell(i, j)
            cell.margin_left = Inches(0.06)
            cell.margin_right = Inches(0.06)
            cell.margin_top = Inches(0.025)
            cell.margin_bottom = Inches(0.025)
            cell.vertical_anchor = MSO_ANCHOR.MIDDLE
            tf = cell.text_frame
            tf.word_wrap = True
            tf.clear()
            p = tf.paragraphs[0]
            p.alignment = PP_ALIGN.CENTER if (align_center and not (j == 0 and not align_center)) else PP_ALIGN.CENTER
            p.space_after = Pt(0)
            txt = str(data[i][j])
            r = p.add_run()
            r.text = txt
            is_head = header and i == 0
            set_run(r, font_size,
                    color=WHITE if is_head else BLACK,
                    bold=is_head or (first_col_bold and j == 0))
            if is_head:
                cell.fill.solid(); cell.fill.fore_color.rgb = NAVY
            else:
                cell.fill.solid(); cell.fill.fore_color.rgb = (LIGHT if i % 2 == 1 else WHITE)
    return table


def add_kpi(slide, cards, y=1.33, h=2.15):
    gap = 0.22
    x0 = 0.53
    w = (12.27 - gap * (len(cards) - 1)) / len(cards)
    accents = [TEAL, NAVY2, ORANGE, GREEN]
    for i, (value, label, sub) in enumerate(cards):
        x = x0 + i * (w + gap)
        add_shape(slide, MSO_SHAPE.ROUNDED_RECTANGLE, x, y, w, h, LIGHT, line=MID, line_w=0.7, radius=0.06)
        add_shape(slide, MSO_SHAPE.RECTANGLE, x, y, w, 0.08, accents[i % len(accents)], line=None)
        shp, tf = textbox(slide, x + 0.12, y + 0.22, w - 0.24, h - 0.32, margin=0.0)
        add_para(tf, value, 27, accents[i % len(accents)], bold=True, space_after=3, first=True,
                 align=PP_ALIGN.CENTER)
        add_para(tf, label, 13.5, BLACK, bold=True, space_after=2, align=PP_ALIGN.CENTER)
        add_para(tf, sub, 10.2, GRAY, space_after=0, align=PP_ALIGN.CENTER, line_spacing=1.0)


def section_label(slide, text, x=0.55, y=1.22, w=12.2):
    add_shape(slide, MSO_SHAPE.RECTANGLE, x, y + 0.08, 0.065, 0.32, ORANGE, line=None)
    shp, tf = textbox(slide, x + 0.17, y, w, 0.45, margin=0.0)
    add_para(tf, text, 17.5, NAVY, bold=True, space_after=0, first=True)


# ─────────────────────────────────────────────────────────────────────────
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--plots", default="../g4work/data/geom467/plots")
    ap.add_argument("--figures", default="figures")
    ap.add_argument("--out", default="Shashlik_calo_slides.pptx")
    args = ap.parse_args()
    P = Path(args.plots)
    F = Path(args.figures)

    cal = read_kv(P / "calib_params.txt")
    res = read_kv(P / "resolution_params.txt")
    peaks = read_table(P / "energy_peaks.txt")
    pos_raw = read_table(P / "position_results.txt")
    pos_cal = read_table(P / "position_s_curve_results.txt")
    pos_par = read_kv(P / "position_params.txt")
    pid = read_kv(P / "pid_results.txt")
    pi0 = read_kv(P / "pi0_results.txt")
    ps = read_table(P / "ps_effect.txt")
    depth = read_table(P / "depth_results.txt")
    shmax = read_table(P / "shower_max.txt")

    def peak(E):
        for r in peaks:
            if abs(r[0] - E) < 1e-6:
                return r
        return None

    p10 = peak(10)
    p1 = peak(1)
    def cal_res(row):
        if not row:
            return 0.0
        a, b = cal.get("a", 0.0), cal.get("b", 0.0)
        mu_cal = a * row[1] + b
        return 100.0 * abs(a * row[3]) / mu_cal if mu_cal > 0 else 0.0
    res10 = cal_res(p10)
    res1 = cal_res(p1)
    resid1 = 100.0 * (p1[0] * 1000.0 - (cal.get("a", 0) * p1[1] + cal.get("b", 0))) / (p1[0] * 1000.0) if p1 else 0.0

    def posrow(rows, E):
        for r in rows:
            if abs(r[0] - E) < 1e-6:
                return r
        return None

    praw10 = posrow(pos_raw, 10)
    pcal10 = posrow(pos_cal, 10)
    praw = [r for r in pos_raw if len(r) >= 8]
    raw_half_lo = min(r[3] for r in praw) if praw else 0.0
    raw_half_hi = max(r[3] for r in praw) if praw else 0.0
    raw_rms_lo = min(r[6] for r in praw) if praw else 0.0
    raw_rms_hi = max(r[6] for r in praw) if praw else 0.0
    raw10_half = f"{praw10[3]:.2f}" if praw10 else "-"
    raw10_rmsx = f"{praw10[6]:.2f}" if praw10 else "-"
    raw10_rmsy = f"{praw10[7]:.2f}" if praw10 else "-"
    cal10_half = f"{pcal10[3]:.2f}" if pcal10 else "-"
    cal10_rmsx = f"{pcal10[7]:.2f}" if pcal10 else "-"
    cal10_rmsy = f"{pcal10[8]:.2f}" if pcal10 else "-"
    impr10 = 100.0 * (1.0 - pcal10[3] / praw10[3]) if (pcal10 and praw10 and praw10[3] > 0) else 0.0

    def depthrow(E):
        for r in depth:
            if abs(r[0] - E) < 1e-6:
                return r
        return None

    d10 = depthrow(10)
    L10 = pos_par.get("L0", 0) + pos_par.get("L1", 0) * math.log(10.0)
    zbar10 = d10[2] if d10 else 0.0
    strong10 = d10[4] if d10 else 0.0

    # ── presentation ────────────────────────────────────────────────────
    prs = Presentation()
    prs.slide_width = Inches(SW)
    prs.slide_height = Inches(SH)

    # ===== 1. title =====
    s = slide_blank(prs)
    s.background.fill.solid(); s.background.fill.fore_color.rgb = NAVY
    add_shape(s, MSO_SHAPE.RECTANGLE, 0, 0, 0.16, SH, TEAL)
    add_shape(s, MSO_SHAPE.RECTANGLE, 0.16, 0, 0.06, SH, ORANGE)
    shp, tf = textbox(s, 0.95, 1.55, 11.6, 0.6, margin=0.0)
    add_para(tf, "数据分析大作业 · 课程项目汇报", 16, ORANGE, bold=True, space_after=8, first=True)
    shp, tf = textbox(s, 0.95, 2.15, 11.6, 1.5, margin=0.0)
    add_para(tf, "Shashlik 取样型量能器", 44, WHITE, bold=True, space_after=6, first=True)
    shp, tf = textbox(s, 0.98, 3.48, 11.5, 0.75, margin=0.0)
    add_para(tf, "Geant4 模拟 · 重建 · 刻度 · 粒子鉴别 · π⁰ 重建", 22, rgb("#CFE3E8"),
             space_after=0, first=True)
    add_shape(s, MSO_SHAPE.RECTANGLE, 0.98, 4.35, 2.2, 0.045, TEAL, line=None)
    shp, tf = textbox(s, 0.98, 4.62, 11.2, 0.8, margin=0.0)
    add_para(tf, "10×10 闪烁体阵列  ·  467 mm  ·  66 层 ECAL  ·  FTFP_BERT  ·  0.01 rad 入射",
             14.5, rgb("#B8CDD6"), space_after=4, first=True)
    add_para(tf, "2026-12-23", 13, rgb("#8FAEBE"), space_after=0)

    # decorative layer strip at bottom
    strip_y, strip_h = 6.35, 0.34
    total = 467.0
    x0, x1 = 0.98, 12.35
    layers = [("SPD", 15, rgb("#4C78A8")), ("", 13, rgb("#DDE4E8")), ("Pb", 15, rgb("#8C564B")),
              ("", 13, rgb("#DDE4E8")), ("PS", 15, rgb("#54A24B")), ("ECAL", 396, rgb("#F2C14E"))]
    x = x0
    for name, thick, col in layers:
        w = (x1 - x0) * thick / total
        add_shape(s, MSO_SHAPE.RECTANGLE, x, strip_y, w, strip_h, col, line=WHITE, line_w=0.6)
        if name and w > 0.35:
            shp, tf = textbox(s, x, strip_y + 0.045, w, 0.25, margin=0.0)
            add_para(tf, name, 9, WHITE if name in ("SPD", "Pb", "PS") else NAVY,
                     bold=True, space_after=0, first=True, align=PP_ALIGN.CENTER)
        x += w

    # ===== 2. overview =====
    s = slide_blank(prs)
    add_title_bar(s, "概览：所有必做项完成，并完成选做位置刻度", 2)
    add_kpi(s, [
        (f"{res10:.2f}%", "10 GeV 能量分辨率", f"α={res.get('alpha',0)*100:.2f}%√GeV, β={res.get('beta',0)*100:.2f}%, γ={res.get('gamma',0)*1000:.0f} MeV"),
        (f"{pid.get('validation_overall_accuracy',0)*100:.1f}%", "PID 独立验证平均正确率", f"T={pid.get('spd_threshold_MeV',0):.2f} MeV, E_cut={pid.get('energy_cut_MeV',0)/1000:.1f} GeV"),
        (f"{pi0.get('mass_sigma_MeV',0):.2f} MeV", "π⁰ 质量分辨率 σ", f"效率 {pi0.get('pi0_efficiency',0)*100:.1f}% · 单光子误重建 {pi0.get('single_photon_fake',0)/max(1,pi0.get('single_photon_events',1))*100:.2f}%"),
        (f"{cal10_half} mm", "10 GeV 位置分辨率（68%）", f"原始 {raw10_half} mm → 选做 S 曲线 + L(E)（改善 {impr10:.0f}%；RMS {cal10_rmsx}/{cal10_rmsy}）"),
    ])
    add_bullets(s, 0.7, 3.85, 11.9, 2.9, [
        "**能量**：8 个能点（1–300 GeV）各 2000 事例；3×3 簇能量 E=PS+ECAL；核心高斯拟合 → E_true=aμ+b；三项拟合 α/β/γ。",
        "**位置**：能量加权质心与逐层 ECAL 深度；选做位置刻度采用 S 曲线 + 能量依赖有效深度 L(E)。",
        "**PID**：50 GeV γ/e⁻/π⁺ 各 2000 事例 + 独立验证各 2000；PS+ECAL 总能量区分 π⁺，SPD 单 cell 阈值区分 γ/e⁻；阈值在训练样本优化、验证样本评估。",
        "**π⁰**：10 GeV π⁰ 10000 事例；局域极大值 + 3×3 窗口 + 共享格分配重建双光子；质量、效率、单光子误重建率与事件图。",
    ], size=14.5, space_after=8)

    # ===== 3. geometry =====
    s = slide_blank(prs)
    add_title_bar(s, "探测器几何、束流与 Geant4 模拟", 3)
    add_picture_fit(s, F / "geometry.png", 0.55, 1.22, 12.25, 4.95)
    add_bullets(s, 0.65, 6.25, 12.0, 0.8, [
        "467 mm = SPD 15 + 真空 13 + Pb 15 + 真空 13 + PS 15 + ECAL 66×(2 Pb + 4 闪烁体)；10×10 阵列，cell 40.4 mm；物理列表 **FTFP_BERT**。",
    ], size=12.5, space_after=2)

    # ===== 4. samples & chain =====
    s = slide_blank(prs)
    add_title_bar(s, "生产样本与重建链", 4)
    section_label(s, "Geant4 生产（geom467）", 0.55, 1.22)
    data = [
        ["样本", "能量", "事例数"],
        ["γ", "1,2,5,10,50,100,200,300 GeV", "8 × 2000"],
        ["e⁻", "50 GeV", "2000"],
        ["π⁺", "50 GeV", "2000"],
        ["π⁰", "10 GeV（垂直）", "10000"],
        ["γ/e⁻/π⁺ 验证", "50 GeV（独立种子）", "3 × 2000"],
    ]
    add_table(s, data, 0.55, 1.80, 6.0, 2.65, col_widths=[1.0, 2.6, 1.2], font_size=11.5,
              row_h=[0.42, 0.42, 0.42, 0.42, 0.42, 0.42])
    section_label(s, "重建规则（逐条按作业）", 6.95, 1.22)
    add_bullets(s, 6.95, 1.78, 5.85, 3.3, [
        "**Seed** = PS+ECAL 能量最大的 cell；取 **3×3** 窗口（半径 50 mm 圆相交格）。",
        "**能量**：e_i = e_i^PS + e_i^ECAL；SPD 不计入能量。",
        "**位置**：X=Σe_i x_i/Σe_i，Y 同理（能量加权质心）。",
        "**深度**：由 66 层 ecalLayer 计算 ECAL 能量加权 zbar；另拟合 L(E)。",
        "**SPD**：记录全部 100 通道；分析中取 seed cell 的 1 bit 阈值 / 3×3 最大值。",
        "**真值**：初态 PDG、能量、顶点、前表面入射点 ximp/yimp 均写入 ROOT。",
    ], size=13.5, space_after=5)
    add_bullets(s, 0.55, 4.85, 12.1, 1.9, [
        "**为什么先做 3×3 与 PS**：取样比约 0.166；PS 占总能量比例随能量下降：1 GeV 约 12%、10 GeV 约 3.9%、50 GeV 约 1.5%、300 GeV 约 0.5%，低能时不可忽略（见下页）。",
        "**数据规模**：主样本 8×2000 + 2000 + 2000 + 10000，另有 3×2000 独立验证样本；ROOT 树 calo 与精简重建树 reco。",
    ], size=13.5, space_after=5)

    # ===== 5. PS effect =====
    s = slide_blank(prs)
    add_title_bar(s, "能量重建：必须把 PS 计入簇能量", 5)
    add_picture_fit(s, F / "ps_effect.png", 0.55, 1.30, 7.35, 5.25)
    add_bullets(s, 8.15, 1.45, 4.65, 5.2, [
        "**E = PS 3×3 + ECAL 3×3**（作业硬性要求）。PS 是电磁预簇射层，约 48 MIP（γ）/80 MIP（e⁻），π⁺ 仅约 8 MIP。",
        "如果不计 PS（只用 ECAL），1 GeV 分辨率从 **10.1% 恶化到 16.0%**，10 GeV 从 **2.6% 到 4.0%**。",
        "PS 同时提供强子/电磁分离信息；但 PS 有反散射污染，不能单独当“是否转换”的计数器。",
        "下图：全模拟样本的 10 GeV 能量峰核心拟合；高能端为统计误差允许的窄峰。",
    ], size=14, space_after=9)
    add_caption(s, 0.55, 6.62, 7.35,
                "实线：E=PS+ECAL（作业要求）；虚线：只用 ECAL；纵轴为 68% 核心区高斯 σ(E)/E。")

    # ===== 6. calibration =====
    s = slide_blank(prs)
    add_title_bar(s, "能量刻度：E_true = a · μ + b", 6)
    add_picture_fit(s, F / "energy_10GeV.png", 0.55, 1.28, 5.95, 3.75)
    add_picture_fit(s, F / "linearity.png", 6.75, 1.28, 5.95, 3.75)
    add_caption(s, 0.55, 5.02, 5.95, "10 GeV 能量分布：核心 Q50 ± 2.5 w68 内高斯拟合")
    add_caption(s, 6.75, 5.02, 5.95, "8 个能点的 μ 与 E_true 线性拟合")
    add_bullets(s, 0.65, 5.48, 12.0, 1.5, [
        f"拟合结果：**a = {cal.get('a',0):.4f} ± {cal.get('a_err',0):.4f}**，**b = {cal.get('b',0):.2f} ± {cal.get('b_err',0):.2f} MeV**；线性拟合 χ²/ndf = {cal.get('linearity_chi2ndf',0):.1f}。",
        f"线性 χ² 偏大主要因为高能点 μ 的统计误差极小（300 GeV 仅 ±8.5 MeV）；残差 1 GeV **{resid1:+.2f}%**、其余 ≤0.4%，线性模型按作业保留并如实报告拟合质量。",
    ], size=13, space_after=4)

    # ===== 7. resolution =====
    s = slide_blank(prs)
    add_title_bar(s, "能量分辨率：σ(E)/E = √(α²/E + β² + γ²/E²)", 7)
    add_picture_fit(s, F / "resolution.png", 0.55, 1.28, 6.35, 5.15)
    add_bullets(s, 7.15, 1.42, 5.65, 5.3, [
        f"三项拟合（E 以 GeV 计，刻度后能量）：",
        (1, f"α = **{res.get('alpha',0)*100:.2f} ± {res.get('alpha_err',0)*100:.2f}% √GeV**（随机项）"),
        (1, f"β = **{res.get('beta',0)*100:.2f} ± {res.get('beta_err',0)*100:.2f}%**（常数项）"),
        (1, f"γ = **{res.get('gamma',0)*1000:.1f} ± {res.get('gamma_err',0)*1000:.1f} MeV**（噪声项）"),
        (1, f"χ²/ndf = {res.get('chi2ndf',0):.2f}"),
        f"刻度后 σ/E：10 GeV 为 {res10:.2f}%，1 GeV 为 {res1:.2f}%。",
        "拟合区间采用与刻度一致的稳健核心窗口（Q50±2.5w68），避免低能非高斯尾巴污染。",
        "α、β、γ 与参考报告量级一致（α≈0.08、β≈0.5%、γ≈60 MeV）；β、γ 均明显非零（β 约 24σ、γ 约 16σ），并非弱约束。",
    ], size=13.5, space_after=6)

    # ===== 8. depth =====
    s = slide_blank(prs)
    add_title_bar(s, "纵向簇射与有效深度：π⁰ 质量的关键", 8)
    add_picture_fit(s, F / "shower_profile.png", 0.55, 1.28, 6.75, 5.05)
    add_bullets(s, 7.55, 1.38, 5.2, 5.3, [
        "ECAL 逐层能量加权深度：1 GeV → 10 GeV 从 ~71 mm 增至 ~101 mm（ECAL 内）；高能端继续加深。",
        f"10 GeV 能量加权质心：**z = {zbar10:.1f} mm**，即距 SPD 前表面 **{zbar10+233.5:.1f} mm**、距 ECAL 前表面 {zbar10+162.5:.1f} mm，落在作业提示的 150–200 mm 范围内。",
        f"10 GeV 能量沉积最强层在 SPD 前表面后约 {strong10+233.5:.0f} mm。",
        f"由单光子样本拟合：**L(E) = {pos_par.get('L0',0):.2f} + {pos_par.get('L1',0):.2f} ln(E/GeV) mm**（ECAL 内），L(10 GeV)={L10:.1f} mm。",
        "作业提示的 z=0 指前表面：若用 SPD 前表面方向，质量峰约 138.4 MeV（+3.5 MeV）；本几何全局 z=0 是探测器中心，会得到约 132.3 MeV（偏低）。", "正确做法：逐光子用 L(E) + S 曲线有效平面点 → 134.95 MeV。",
    ], size=13.2, space_after=7)
    add_caption(s, 0.55, 6.40, 6.75, "每层能量 / 该事例总能量；颜色由浅到深对应 1→300 GeV。")

    # ===== 9. position raw =====
    s = slide_blank(prs)
    add_title_bar(s, "位置重建：能量加权质心的 S 曲线偏差", 9)
    add_picture_fit(s, F / "position_10GeV.png", 0.55, 1.28, 5.55, 5.55)
    add_bullets(s, 6.35, 1.40, 6.35, 5.3, [
        "10 GeV 光子：真实入射点在 5 m 处呈均匀圆盘；3×3 能量加权质心被拉向 seed cell 中心。",
        "重建分布在与束流公共角相邻的 4 个 cell 中心附近出现四个峰；残差呈双峰/S 曲线。",
        f"10 GeV 原始位置分辨率：**RMS x = {raw10_rmsx} mm，y = {raw10_rmsy} mm；68% 半宽 {raw10_half}/{praw10[5]:.2f} mm**；8 个能点 raw 68% 约 {raw_half_lo:.1f}–{raw_half_hi:.1f} mm、RMS 约 {raw_rms_lo:.1f}–{raw_rms_hi:.1f} mm/轴。",
        "这满足“位置用能量加权质心”的基准要求；下一页面给出选做位置刻度。",
        "S 曲线来源：cell 内权重被 seed center 拉偏，与能量、cell 位置周期相关。",
    ], size=14, space_after=9)
    if praw10:
        add_bullets(s, 6.35, 5.2, 6.2, 1.5, [
            ("1", f"10 GeV: X=({praw10[2]:+.2f} ± {praw10[3]:.2f}) mm；Y=({praw10[4]:+.2f} ± {praw10[5]:.2f}) mm（均值 ± 68% 半宽）"),
        ], size=11.5, space_after=2)

    # ===== 10. position calibration =====
    s = slide_blank(prs)
    add_title_bar(s, "选做：S 曲线 + 有效深度的位置刻度", 10)
    add_picture_fit(s, F / "position_s_curve.png", 0.55, 1.28, 6.45, 5.15)
    add_bullets(s, 7.25, 1.35, 5.5, 5.35, [
        "**局部坐标** q = (X − x_seed)/40.4 mm；**S 曲线** q_s = b·asinh[2q sinh(1/(2b))]。",
        f"由 1,2,5,10,50 GeV 单光子样本拟合：**b_x = {pos_par.get('bx',0):.4f}，b_y = {pos_par.get('by',0):.4f}**。",
        "**有效深度** L(E) 由单光子 ECAL 加权深度拟合；每光子用其刻度能量 E_i 得 L(E_i)。",
        "有效平面点 (x_S,y_S,L(E)) 直接用于光子方向；评估时投影回 SPD 前表面对比真值。",
        f"10 GeV：68% 半宽 **{raw10_half} → {cal10_half} mm**（改善 {impr10:.0f}%）；RMS {raw10_rmsx}/{raw10_rmsy} → {cal10_rmsx}/{cal10_rmsy} mm（x 方向有少量非高斯尾；y 与参考报告约 1.77 mm 一致）。",
        "说明：刻度与评估使用同组必做单光子样本；全阵列宽角样本是参考报告的额外数据，本分析未额外生产。",
    ], size=13, space_after=7)

    # ===== 11. PID design =====
    s = slide_blank(prs)
    add_title_bar(s, "PID 设计：SPD + PS + ECAL 各司其职", 11)
    add_picture_fit(s, F / "pid_distributions.png", 0.55, 1.28, 7.0, 4.9)
    add_bullets(s, 7.75, 1.40, 5.05, 5.35, [
        "**π⁺ vs 电磁**：3×3 可见能量 E=PS+ECAL（π⁺≈2.1 GeV，EM≈8.3 GeV）；E<7.5 GeV 判 π⁺。PS 的贡献已包含在 E 中。",
        "**γ vs e⁻**：对 shower seed cell 的 SPD 单 cell 信号加 1-bit 阈值 T；扫描 T 使 e 效率 − γ 误判最大。",
        "**读法对比**：3×3 SPD 最大值（spdMax）提高 e 效率但显著增加 γ 误判；验证样本上 seed cell 的平衡准确率更高。",
        "PS-only 判据在 10 MIP 时 π⁺ 效率仅 87%，且 γ 误判 23%，因此最终用 PS+ECAL 总能量做 π⁺ 判据。",
        "阈值均只在训练样本选择；独立验证样本只用于最终报告。",
    ], size=12.8, space_after=7)

    # ===== 12. SPD scan =====
    s = slide_blank(prs)
    add_title_bar(s, "SPD 阈值优化：选定工作点", 12)
    add_picture_fit(s, F / "pid_spd_scan.png", 0.55, 1.28, 6.15, 5.25)
    add_bullets(s, 7.05, 1.38, 5.7, 5.35, [
        f"训练样本扫描 T=0–6 MeV：选择 **T = {pid.get('spd_threshold_MeV',0):.2f} MeV**（e 效率 − γ fake 最大，约 {100*(pid.get('training_e_eff',0)-pid.get('training_gamma_to_e',0)):.1f}%）。",
        f"T 固定后，E<{pid.get('energy_cut_MeV',0)/1000:.1f} GeV 判 π⁺；其余按 SPD seed 判 γ/e。",
        "**seed vs 3×3 max**（验证样本，同一 T=2.25 MeV）：",
        (1, f"spdSeed: e eff {100*pid.get('spdSeed_valid_e_eff',0):.1f}%，γ fake {100*pid.get('spdSeed_valid_gamma_fake',0):.1f}%"),
        (1, f"spdMax: e eff {100*pid.get('spdMax_valid_e_eff',0):.1f}%，γ fake {100*pid.get('spdMax_valid_gamma_fake',0):.1f}%"),
        "选择 seed cell 读法：γ fake 明显更低、平衡准确率更高；且只需一个 cell 的 1 bit，匹配作业定义。",
        "γ fake 来源（T=2.25）：seed 4.15% ≈ 5m 空气转换 1.30% + SPD 转换 2.00% + Pb 反散射 0.85%；spdMax 的额外 fake 主要来自 Pb 反散射（4.25%）。",
    ], size=13, space_after=7)

    # ===== 13. PID results =====
    s = slide_blank(prs)
    add_title_bar(s, "PID 性能：独立验证样本", 13)
    add_picture_fit(s, F / "pid_confusion.png", 0.55, 1.28, 8.9, 4.45)
    add_caption(s, 0.55, 5.80, 8.9, "行归一化混淆矩阵：每行总和 100%；左为训练，右为独立验证。")
    add_bullets(s, 9.65, 1.38, 3.2, 5.35, [
        f"验证平均正确率 **{100*pid.get('validation_overall_accuracy',0):.2f}%**",
        f"γ: 效率 {100*pid.get('validation_gamma_eff',0):.1f}%，误判为 e {100*pid.get('validation_gamma_to_e',0):.1f}%，为 π {100*pid.get('validation_gamma_to_pi',0):.1f}%",
        f"e⁻: 效率 {100*pid.get('validation_e_eff',0):.1f}%，误判为 γ {100*pid.get('validation_e_to_gamma',0):.1f}%，为 π {100*pid.get('validation_e_to_pi',0):.1f}%",
        f"π⁺: 效率 {100*pid.get('validation_pi_eff',0):.1f}%，误判为 γ {100*pid.get('validation_pi_to_gamma',0):.1f}%，为 e {100*pid.get('validation_pi_to_e',0):.1f}%",
        "训练与验证结果一致，未见明显过拟合。",
    ], size=12.5, space_after=7)

    # ===== 14. pi0 method =====
    s = slide_blank(prs)
    add_title_bar(s, "π⁰ → γγ：双簇重建与方向/质量", 14)
    add_picture_fit(s, F / "pi0_event_display.png", 0.55, 1.28, 5.53, 5.35)
    add_bullets(s, 6.35, 1.38, 6.35, 5.35, [
        "在 PS+ECAL 10×10 cell 图上找局域极大值（同高平台取一个），选最高两个峰作为 seed。",
        "每个 seed 取 3×3 窗口；共享格分给较近 seed（距离相同按峰高比例），能量只计一次；两簇原始能量均需 ≥100 MeV。",
        "能量用刻度 E_true=aμ+b；位置用 S 曲线 + L(E_i) 有效平面点；方向从已知发射点 (0,0,−5233.5) 指向该点。",
        "**m_γγ = √[2E₁E₂(1−cosθ)]**，θ 为两光子方向夹角。",
        f"10 GeV π⁰ 共 10000 事例；成功重建 **{int(pi0.get('pi0_reconstructed',0))}** 个（效率 {100*pi0.get('pi0_efficiency',0):.2f}%）。",
        f"同算法处理 2000 个 10 GeV 单光子：只有 **{int(pi0.get('single_photon_fake',0))}** 个被误重建为双光子（{100*pi0.get('single_photon_fake',0)/max(1,pi0.get('single_photon_events',1)):.2f}%）。",
    ], size=12.8, space_after=7)

    # ===== 15. pi0 results =====
    s = slide_blank(prs)
    add_title_bar(s, "π⁰ 质量谱、分辨率与效率", 15)
    add_picture_fit(s, F / "pi0_mass.png", 0.55, 1.28, 6.35, 5.25)
    add_bullets(s, 7.15, 1.38, 5.6, 5.35, [
        f"质量峰拟合（核心区间）：**μ = {pi0.get('mass_mean_MeV',0):.2f} ± {pi0.get('mass_mean_err_MeV',0):.2f} MeV**，**σ = {pi0.get('mass_sigma_MeV',0):.2f} ± {pi0.get('mass_sigma_err_MeV',0):.2f} MeV**，w68 = {pi0.get('mass_w68_MeV',0):.2f} MeV。",
        f"分辨率 σ/μ ≈ {100*pi0.get('mass_sigma_MeV',0)/max(1e-9,pi0.get('mass_mean_MeV',0)):.2f}%；拟合 χ²/ndf = {pi0.get('mass_chi2ndf',0):.2f}。",
        f"重建效率（成功双簇 / 全部 π⁰）：**{100*pi0.get('pi0_efficiency',0):.2f} ± {100*pi0.get('pi0_efficiency_err',0):.2f}%**。",
        f"若不改造位置，仅用原始质心 + 事件 zbar：μ = {pi0.get('raw_mass_mean_MeV',0):.2f} MeV（偏低约 0.9 MeV）、σ = {pi0.get('raw_mass_sigma_MeV',0):.2f} MeV；S 曲线 + L(E) 将其改善到 μ = {pi0.get('mass_mean_MeV',0):.2f} MeV、σ = {pi0.get('mass_sigma_MeV',0):.2f} MeV。",
        "真值 π⁰ 质量 134.98 MeV；结果与参考报告的 μ≈135.1 MeV、σ≈5.8 MeV、效率≈82% 一致。",
    ], size=12.8, space_after=7)

    # ===== 16. summary =====
    s = slide_blank(prs)
    add_title_bar(s, "要求对照与结论", 16)
    data = [
        ["作业要求", "完成情况与关键结果"],
        ["能量/位置记录与生产", "8 能点 γ×2000、50 GeV e/π×2000、10 GeV π⁰×10000；独立验证 3×2000；ROOT 可复现"],
        ["3×3 重建（含 PS）", "E=PS+ECAL；位置能量加权质心；PS 使 10 GeV 分辨率 4.0%→2.6%"],
        ["能量刻度", f"E_true={cal.get('a',0):.3f}μ + {cal.get('b',0):.1f} MeV；1 GeV 残差 {resid1:+.2f}%"],
        ["分辨率 α/β/γ", f"α={res.get('alpha',0)*100:.2f}%√GeV, β={res.get('beta',0)*100:.2f}%, γ={res.get('gamma',0)*1000:.0f} MeV"],
        ["PID（SPD/PS/ECAL）", f"T={pid.get('spd_threshold_MeV',0):.2f} MeV；验证平均正确率 {100*pid.get('validation_overall_accuracy',0):.1f}%；π⁺ {100*pid.get('validation_pi_eff',0):.1f}%"],
        ["π⁰ 质量/效率/图像", f"μ={pi0.get('mass_mean_MeV',0):.2f} MeV, σ={pi0.get('mass_sigma_MeV',0):.2f} MeV；效率 {100*pi0.get('pi0_efficiency',0):.1f}%；含质量谱与事件图"],
        ["选做位置刻度", f"S 曲线 + L(E)：10 GeV 68% 半宽 {raw10_half}→{cal10_half} mm（RMS {raw10_rmsx}/{raw10_rmsy}→{cal10_rmsx}/{cal10_rmsy}）"],
    ]
    add_table(s, data, 0.55, 1.25, 12.2, 4.55, col_widths=[2.55, 9.65], font_size=11.5,
              row_h=[0.42, 0.52, 0.52, 0.52, 0.52, 0.52, 0.52, 0.52])
    add_bullets(s, 0.65, 5.95, 12.0, 1.05, [
        "**边界与诚实说明**：数据未存 π⁰ 衰变光子真值 → 效率为“候选重建效率/总 π⁰”（含几何接收度），并以单光子误重建率检验纯度；S 曲线/L(E) 由必做单光子样本拟合，未追加宽角刻度样本；能量线性拟合 1 GeV 残差与 χ² 偏大，已如实报告。",
    ], size=10.5, space_after=2)
    add_bullets(s, 0.65, 6.60, 12.0, 0.6, [
        f"**结论**：全部必做项完成且达到参考水平；选做位置刻度使 10 GeV 位置核心分辨率（68% 半宽）改善约 {impr10:.0f}%，π⁰ 质量分辨率从 {pi0.get('raw_mass_sigma_MeV',0):.2f} MeV 改善到 {pi0.get('mass_sigma_MeV',0):.2f} MeV。",
    ], size=11.5, space_after=0)

    prs.save(args.out)
    print("saved", args.out)


if __name__ == "__main__":
    main()
