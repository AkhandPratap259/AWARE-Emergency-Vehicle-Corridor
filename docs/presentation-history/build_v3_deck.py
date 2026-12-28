"""Build the v3 AWARE progress deck (from v2, 22 slides -> 19 slides).

User instructions, 8 Dec 2026:
  1. Literature Review: rebuild it in the Group 4 PDF's format — a
     5-column table (Ref. No. | Year & publisher | Title of the Paper |
     Concept of the Paper | Limitations), all 5 refs on ONE slide, on
     the plain background of this deck. Content is still the AWARE
     refs from the user's own PDF. Publishers added only where
     verified by web search (see the v3 report); [1]'s publisher
     could not be verified, so it shows the year only.
  2. Proposed Methodology: the dynamic-states strip (NORMAL / MONITOR
     / PREPARE / ACTIVE / RELEASE) is removed; the workflow is put
     there instead (compact, drawn natively). The separate workflow
     slide is removed. The "Safety comes first" bullets stay, compact.
  3. System Architecture: redrawn richly, as good as the Figure 4
     image — coloured sub-boxes, traffic-light modules, ESP32 badges,
     the ESP-NOW fan-out — all native shapes, not a pasted image.
  4. Dataset / Experimental Setup: a flowchart is added in the same
     slide, under the bullets.
  5. Result Analysis page: removed completely (the photos live on
     in the Implementing Hardware slide).
  6. "Working Prototype" is renamed "Implementing Hardware"
     (heading and TOC).
  7. Timeline: remade as a flowchart (snake flow, status on each
     phase), in the same native-flow style as the workflow.
  8. Everything is done to show human effort: aligned, consistent,
     checked by rendering every changed slide.

Output: AWARE_Progress_Presentation_v3.pptx (19 slides).
Run: python3 build_v3_deck.py
"""
import shutil
import os
import copy
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.enum.shapes import MSO_SHAPE, MSO_CONNECTOR
from pptx.oxml.ns import qn

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "AWARE_Progress_Presentation_v2.pptx")
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v3.pptx")

ORANGE = RGBColor(0xE4, 0x83, 0x12)
MAROON = RGBColor(0xBD, 0x58, 0x2C)
DARK = RGBColor(0x1A, 0x1A, 0x1A)
GREY = RGBColor(0x59, 0x59, 0x59)
MIDGREY = RGBColor(0x8A, 0x8A, 0x8A)
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
TNR = "Times New Roman"
BAND = RGBColor(0xFD, 0xF3, 0xE7)
HDR_GREY = RGBColor(0xED, 0xED, 0xED)

F_BLUE, F_BLUE_E = RGBColor(0xD6, 0xE4, 0xF0), RGBColor(0x7A, 0x9B, 0xB5)
F_GREEN, F_GREEN_E = RGBColor(0xDD, 0xEB, 0xD3), RGBColor(0x8F, 0xA9, 0x8A)
F_PURPLE, F_PURPLE_E = RGBColor(0xE4, 0xDF, 0xEC), RGBColor(0xB4, 0xA7, 0xD6)
F_YELLOW, F_YELLOW_E = RGBColor(0xFD, 0xF3, 0xC4), RGBColor(0xC9, 0xA2, 0x27)
F_ORANGE, F_ORANGE_E = RGBColor(0xFD, 0xE3, 0xB8), RGBColor(0xD9, 0xA4, 0x41)
F_PINK, F_PINK_E = RGBColor(0xF6, 0xD5, 0xD5), RGBColor(0xC9, 0x8A, 0x8A)
F_LINE = RGBColor(0x40, 0x40, 0x40)
HDR_BG = [RGBColor(0xD9, 0xE2, 0xF3), RGBColor(0xE2, 0xEF, 0xDA),
          RGBColor(0xE4, 0xDF, 0xEC), RGBColor(0xFC, 0xE4, 0xD6),
          RGBColor(0xF8, 0xD7, 0xDA)]

shutil.copy(SRC, OUT)
prs = Presentation(OUT)
BLANK = prs.slide_layouts[6]


def tb(slide, x, y, w, h, anchor=MSO_ANCHOR.TOP):
    box = slide.shapes.add_textbox(Inches(x), Inches(y),
                                   Inches(w), Inches(h))
    tf = box.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    for m in ("margin_left", "margin_right"):
        setattr(tf, m, Inches(0.05))
    for m in ("margin_top", "margin_bottom"):
        setattr(tf, m, Inches(0.01))
    return box, tf


def para(tf, first=False):
    return tf.paragraphs[0] if first else tf.add_paragraph()


def run(p, text, size, bold=False, color=DARK, font=TNR, italic=False):
    r = p.add_run()
    r.text = text
    r.font.size = Pt(size)
    r.font.bold = bold
    r.font.color.rgb = color
    r.font.name = font
    r.font.italic = italic
    return r


def shape(slide, kind, x, y, w, h, fill=None, line=None, lw=1.0):
    sh = slide.shapes.add_shape(kind, Inches(x), Inches(y),
                                Inches(w), Inches(h))
    sh.shadow.inherit = False
    if fill is None:
        sh.fill.background()
    else:
        sh.fill.solid()
        sh.fill.fore_color.rgb = fill
    if line is None:
        sh.line.fill.background()
    else:
        sh.line.color.rgb = line
        sh.line.width = Pt(lw)
    return sh


def shape_text(sh, lines, anchor=MSO_ANCHOR.MIDDLE):
    tf = sh.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    for m in ("margin_left", "margin_right"):
        setattr(tf, m, Inches(0.06))
    for m in ("margin_top", "margin_bottom"):
        setattr(tf, m, Inches(0.02))
    for i, (text, size, bold, color) in enumerate(lines):
        p = para(tf, first=(i == 0))
        p.alignment = PP_ALIGN.CENTER
        p.line_spacing = 1.0
        run(p, text, size, bold=bold, color=color)
    return tf


def arrow(slide, x1, y1, x2, y2, color=F_LINE, width=1.5, dashed=False):
    cn = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT,
                                    Inches(x1), Inches(y1),
                                    Inches(x2), Inches(y2))
    cn.line.color.rgb = color
    cn.line.width = Pt(width)
    ln = cn.line._get_or_add_ln()
    ln.append(ln.makeelement(qn("a:tailEnd"),
                             {"type": "triangle", "w": "med",
                              "len": "med"}))
    if dashed:
        ln.append(ln.makeelement(qn("a:prstDash"), {"val": "dash"}))
    cn.shadow.inherit = False
    return cn


def line(slide, x1, y1, x2, y2, color=F_LINE, width=1.5, dashed=False):
    cn = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT,
                                    Inches(x1), Inches(y1),
                                    Inches(x2), Inches(y2))
    cn.line.color.rgb = color
    cn.line.width = Pt(width)
    if dashed:
        ln = cn.line._get_or_add_ln()
        ln.append(ln.makeelement(qn("a:prstDash"), {"val": "dash"}))
    cn.shadow.inherit = False
    return cn


def heading(slide, title):
    box, tf = tb(slide, 1.26, 1.15, 11.08, 0.59)
    run(para(tf, first=True), title, 36, bold=True)
    shape(slide, MSO_SHAPE.RECTANGLE, 1.26, 1.89, 11.08, 0.06,
          fill=ORANGE)


def slide_number(slide, n):
    box, tf = tb(slide, 12.54, 7.18, 0.31, 0.12)
    p = para(tf, first=True)
    p.alignment = PP_ALIGN.RIGHT
    run(p, str(n), 10, color=DARK)


def pill(slide, x, y, w, h, text, fill, color=DARK):
    sh = shape(slide, MSO_SHAPE.ROUNDED_RECTANGLE, x, y, w, h,
               fill=fill, line=None)
    try:
        sh.adjustments[0] = 0.5
    except Exception:
        pass
    shape_text(sh, [(text, 10, True, color)])
    return sh


def find_slide(substr):
    for s in prs.slides:
        for sh in s.shapes:
            if sh.has_text_frame and substr in sh.text_frame.text:
                return s
    return None


def delete_slide(slide):
    rId = None
    for rel in prs.part.rels.values():
        if rel.target_part is slide.part:
            rId = rel.rId
            break
    assert rId is not None, "no rel for slide"
    sldIdLst = prs.slides._sldIdLst
    for sldId in list(sldIdLst):
        if sldId.rId == rId:
            sldIdLst.remove(sldId)
    prs.part.drop_rel(rId)


def clear_slide(slide, keep_head=True):
    """Remove every shape except (optionally) the heading textbox and
    the orange line and the slide-number box."""
    for sh in list(slide.shapes):
        if keep_head and sh.has_text_frame:
            t = sh.text_frame.text.strip()
            if sh.top < Inches(1.8) and t:
                continue
        if keep_head and sh.shape_type == 1 and sh.top > Inches(1.8) \
                and sh.top < Inches(2.0):
            continue  # the orange line under the heading
        if sh.has_text_frame and sh.text_frame.text.strip().isdigit() \
                and sh.left > Inches(12) and sh.top > Inches(7):
            continue  # slide number
        sh._element.getparent().remove(sh._element)


# =====================================================================
# 1. Delete the three slides that go away
# =====================================================================
for marker in ("LITERATURE REVIEW (continued..)",
               "WORKFLOW OF PROPOSED SOLUTION", "RESULT ANALYSIS"):
    s = find_slide(marker)
    assert s is not None, marker
    delete_slide(s)
print("slides after deletion:", len(prs.slides))
# new indices (0-based):
# 0 Title, 1 TOC, 2 Intro, 3 Problem, 4 Objectives, 5 LR, 6 Research
# Gap, 7 Methodology, 8 Architecture, 9 Dataset, 10 Work Completed,
# 11 Preliminary Results, 12 Implementing Hardware, 13 Challenges,
# 14 Future Work, 15 Timeline, 16 Conclusion, 17 References, 18 Thank You

# =====================================================================
# 2. TOC — remove "Workflow of Proposed Solution" and "Result
#    Analysis"; rename "Working Prototype" to "Implementing Hardware"
# =====================================================================
toc = prs.slides[1]


def remove_para(tf, marker):
    for p in list(tf.paragraphs):
        if marker in p.text:
            p._p.getparent().remove(p._p)
            return True
    return False


def rename_para(tf, marker, new_text):
    for p in tf.paragraphs:
        if marker in p.text:
            runs = p.runs
            if len(runs) >= 2:
                runs[1].text = new_text
            else:
                runs[0].text = "\u2192 " + new_text
            return True
    return False


for sh in toc.shapes:
    if not sh.has_text_frame:
        continue
    tf = sh.text_frame
    remove_para(tf, "Workflow of Proposed Solution")
    remove_para(tf, "Result Analysis")
    rename_para(tf, "Working Prototype", "Implementing Hardware")
print("TOC updated")

# =====================================================================
# 3. Literature Review — Group 4 format, all 5 refs on one slide,
#    plain background (the deck's own). Table built as native shapes
#    (a real pptx table, like the Group 4 slide).
# =====================================================================
lr = prs.slides[5]
clear_slide(lr)
# the heading says LITERATURE REVIEW already; keep it.
# Column widths (total 12.13, x 0.6 -> 12.73)
COLS = [0.65, 1.55, 3.35, 3.35, 3.23]
ROWS = [
    ("[1]", "2020",
     "Connected-vehicle lane pre-clearing and routing: from microscopic cooperation to routing decisions",
     "\u2022 Pre-clears a lane for the emergency vehicle using connected vehicles.\n\u2022 Works from microscopic cooperation between vehicles up to routing decisions.",
     "\u2022 Needs fully connected vehicles; no low-cost prototype."),
    ("[2]", "2022\n(Electronics,\nMDPI)",
     "Distributed intersection management with emergency vehicles",
     "\u2022 Manages intersections in a distributed way, with emergency vehicles in mind.",
     "\u2022 No moving states across successive junctions."),
    ("[3]", "2023\n(Measurement:\nSensors)",
     "Sensor-based traffic signal pre-emption for emergency vehicles using an efficient short-range communication network",
     "\u2022 Pre-empts the traffic signal for an emergency vehicle using sensors.\n\u2022 Uses an efficient short-range communication network.",
     "\u2022 Single signals only; no moving corridor."),
    ("[4]", "2024\n(arXiv)",
     "DSRC-based V2X-enabled emergency-vehicle alert system with dashboard",
     "\u2022 Alerts drivers about an emergency vehicle over DSRC-based V2X.\n\u2022 Shows the alert on a dashboard.",
     "\u2022 Alerting only; no junction coordination."),
    ("[5]", "2025\n(Sensors,\nMDPI)",
     "V2I communication strategies for emergency-vehicle priority and pedestrian safety in urban environments",
     "\u2022 Gives an emergency vehicle priority at intersections over V2I communication.\n\u2022 Warns drivers about pedestrians at crossings.",
     "\u2022 No sequential states with passage verification."),
]
tbl_shape = lr.shapes.add_table(6, 5, Inches(0.6), Inches(2.05),
                                Inches(12.13), Inches(4.7))
tbl = tbl_shape.table
# column widths
for j, w in enumerate(COLS):
    tbl.columns[j].width = Inches(w)
# header
headers = ["Ref.\nNo.", "Year &\npublisher", "Title of the Paper",
           "Concept of the Paper", "Limitations"]
for j, h in enumerate(headers):
    c = tbl.cell(0, j)
    c.fill.solid()
    c.fill.fore_color.rgb = HDR_GREY
    tf = c.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    run(p, h, 12, bold=True)
# body rows
for i, (ref, yr, title, concept, lim) in enumerate(ROWS, 1):
    vals = [ref, yr, title, concept, lim]
    for j, v in enumerate(vals):
        c = tbl.cell(i, j)
        c.fill.solid()
        c.fill.fore_color.rgb = WHITE
        tf = c.text_frame
        tf.word_wrap = True
        tf.vertical_anchor = MSO_ANCHOR.MIDDLE
        for m in ("margin_left", "margin_right"):
            setattr(tf, m, Inches(0.07))
        for m in ("margin_top", "margin_bottom"):
            setattr(tf, m, Inches(0.04))
        first = True
        for ln in v.split("\n"):
            p = tf.paragraphs[0] if first else tf.add_paragraph()
            first = False
            p.line_spacing = 1.0
            if j == 0:
                p.alignment = PP_ALIGN.CENTER
                run(p, ln, 11, bold=True)
            elif j == 2:
                p.alignment = PP_ALIGN.LEFT
                run(p, ln, 11, bold=True)
            else:
                p.alignment = PP_ALIGN.LEFT
                run(p, ln, 11)
# row heights: header + 5 rows, sized to the content
tbl.rows[0].height = Inches(0.5)
heights = [0.75, 0.6, 0.95, 0.75, 0.85]
for i, h in enumerate(heights, 1):
    tbl.rows[i].height = Inches(h)
# grid borders: use the "Table Grid" table style (black grid lines,
# no banding), then the grey header / white body fills above give the
# Group 4 look.
tblPr = tbl._tbl.tblPr
tblPr.set("firstRow", "0")
tblPr.set("bandRow", "0")
style_el = tblPr.find(qn("a:tableStyleId"))
if style_el is None:
    style_el = tblPr.makeelement(qn("a:tableStyleId"), {})
    tblPr.append(style_el)
style_el.text = "{2D5ABB26-0587-4C30-8999-92F81FD0307C}"
print("Literature Review rebuilt (Group 4 format)")


# =====================================================================
# 4. Proposed Methodology — dynamic-states strip removed; the workflow
#    is put here instead (compact, native). Safety bullets stay below.
# =====================================================================
meth = prs.slides[7]
# remove the state strip (5 boxes + 4 arrow pictures), the sub-caption,
# and the two state notes. Keep heading, line, "Safety comes first:"
# and the safety-bullets box (moved down and compacted).
for sh in list(meth.shapes):
    if sh.has_text_frame:
        t = sh.text_frame.text.strip()
        if t.startswith("The corridor moves with the ambulance"):
            sh._element.getparent().remove(sh._element)
        elif t.startswith("These are dynamic states only"):
            sh._element.getparent().remove(sh._element)
        elif t.startswith("After RELEASE, the junction returns"):
            sh._element.getparent().remove(sh._element)
        elif t.startswith("Safety comes first"):
            sh.top = Inches(5.78)
            sh.height = Inches(0.28)
            for pg in sh.text_frame.paragraphs:
                for r in pg.runs:
                    r.font.size = Pt(14)
        elif t.startswith("\u2192 Priority only after authenticated"):
            sh.top = Inches(6.06)
            sh.height = Inches(0.89)
            for pg in sh.text_frame.paragraphs:
                pg.space_after = Pt(3)
                pg.line_spacing = 0.95
                for r in pg.runs:
                    r.font.size = Pt(11)
        elif sh.top > Inches(2.0) and sh.top < Inches(4.0):
            # the state boxes (NORMAL / MONITOR / ... / RELEASE) — they
            # carry text, so they are caught by the text-frame branch
            sh._element.getparent().remove(sh._element)
    elif sh.shape_type == 1 and sh.top > Inches(2.0) and sh.top < Inches(4.0):
        sh._element.getparent().remove(sh._element)  # state boxes
    elif sh.shape_type == 13:  # the 4 arrow pictures between states
        sh._element.getparent().remove(sh._element)

# compact workflow (spine centre x 6.67, boxes w 5.2)
CX = 6.67
BX, BW = 4.07, 5.2
steps = [
    ("1  Authenticated emergency activation",
     "Ambulance keypad + toggle \u2022 PIN verification", F_BLUE, F_BLUE_E),
    ("2  Ambulance position and route inputs",
     "Indoor 1,400 m route \u2022 Outdoor GNSS + MPU6050", F_GREEN, F_GREEN_E),
    ("3  Route, ETA and vehicle-state calculation",
     "Conventional ETA \u2022 V1\u2013V3 positions \u2022 Random Forest: planned",
     F_BLUE, F_BLUE_E),
    ("4  Ambulance-mounted decision engine (Raspberry Pi \u2014 planned)",
     "States: NORMAL \u2192 MONITOR \u2192 PREPARE \u2192 ACTIVE \u2192 RELEASE",
     F_PURPLE, F_PURPLE_E),
]
y = 2.02
for title, detail, fc, ec in steps:
    sh = shape(meth, MSO_SHAPE.ROUNDED_RECTANGLE, BX, y, BW, 0.38,
               fill=fc, line=ec, lw=1.25)
    shape_text(sh, [(title, 10, True, DARK), (detail, 8, False, GREY)])
    if y > 2.02:
        arrow(meth, CX, y - 0.04, CX, y - 0.005)
    y += 0.42
# diamond 1
dia1 = shape(meth, MSO_SHAPE.DIAMOND, 5.42, y, 2.5, 0.52,
             fill=F_YELLOW, line=F_YELLOW_E, lw=1.25)
shape_text(dia1, [("Authenticated, current", 10, True, DARK),
                  ("and safe to act?", 10, True, DARK)])
arrow(meth, CX, y - 0.04, CX, y - 0.005)
D1Y = y + 0.26
# NO branch (left)
line(meth, 5.42, D1Y, 3.4, D1Y)
arrow(meth, 3.4, D1Y, 3.4, 4.30)
pill(meth, 3.05, D1Y - 0.16, 0.7, 0.32, "NO", F_PINK)
rej = shape(meth, MSO_SHAPE.ROUNDED_RECTANGLE, 2.05, 4.30, 2.7, 0.38,
            fill=F_BLUE, line=F_BLUE_E, lw=1.25)
shape_text(rej, [("Reject priority / safe normal", 10, True, DARK),
                 ("Log invalid, stale or unsafe request", 8, False, GREY)])
arrow(meth, 3.4, 4.68, 3.4, 4.74)
log = shape(meth, MSO_SHAPE.ROUNDED_RECTANGLE, 2.05, 4.74, 2.7, 0.38,
            fill=F_GREEN, line=F_GREEN_E, lw=1.25)
shape_text(log, [("Event log and monitoring", 10, True, DARK),
                 ("Commands \u2022 acks \u2022 timeouts \u2022 \u21ba back to engine",
                  8, False, GREY)])
# YES branch (right)
line(meth, 7.92, D1Y, 9.94, D1Y)
arrow(meth, 9.94, D1Y, 9.94, 4.30)
pill(meth, 8.6, D1Y - 0.16, 0.7, 0.32, "YES", F_GREEN)
app = shape(meth, MSO_SHAPE.ROUNDED_RECTANGLE, 8.59, 4.30, 2.7, 0.38,
            fill=F_ORANGE, line=F_ORANGE_E, lw=1.25)
shape_text(app, [("Approved commands via ESP-NOW", 10, True, DARK),
                 ("Ambulance ESP32 \u2192 selected wireless nodes", 8,
                  False, GREY)])
arrow(meth, 9.94, 4.68, 9.94, 4.74)
out = shape(meth, MSO_SHAPE.ROUNDED_RECTANGLE, 8.59, 4.74, 2.7, 0.38,
            fill=F_GREEN, line=F_GREEN_E, lw=1.25)
shape_text(out, [("Signal outputs + targeted OLED alerts", 10, True, DARK),
                 ("Signal Controller \u2022 V1\u2013V3 OLED", 8, False, GREY)])
# diamond 2 (Passage confirmed?) fed by the Signal outputs box
line(meth, 9.94, 5.12, 9.94, 5.16)
line(meth, 9.94, 5.16, CX, 5.16)
arrow(meth, CX, 5.16, CX, 5.20)
dia2 = shape(meth, MSO_SHAPE.DIAMOND, 5.42, 5.20, 2.5, 0.52,
             fill=F_YELLOW, line=F_YELLOW_E, lw=1.25)
shape_text(dia2, [("Passage confirmed?", 10, True, DARK),
                  ("Simulated exit crossing", 8, False, GREY)])
D2Y = 5.20 + 0.26
line(meth, 5.42, D2Y, 4.4, D2Y)
pill(meth, 4.55, D2Y - 0.16, 0.7, 0.32, "NO", F_PINK)
cont = shape(meth, MSO_SHAPE.ROUNDED_RECTANGLE, 1.7, D2Y - 0.21, 2.7, 0.42,
             fill=F_BLUE, line=F_BLUE_E, lw=1.25)
shape_text(cont, [("Continue / fail safely", 10, True, DARK),
                  ("Stale >5s or ACTIVE >45s \u2192 NORMAL", 8, False, GREY)])
line(meth, 7.92, D2Y, 9.0, D2Y)
pill(meth, 8.15, D2Y - 0.16, 0.7, 0.32, "YES", F_GREEN)
rel = shape(meth, MSO_SHAPE.ROUNDED_RECTANGLE, 9.0, D2Y - 0.21, 2.7, 0.42,
            fill=F_GREEN, line=F_GREEN_E, lw=1.25)
shape_text(rel, [("RELEASE \u2192 NORMAL", 10, True, DARK),
                 ("Log and advance corridor", 8, False, GREY)])
print("Methodology rebuilt (workflow in place of the state strip)")

# =====================================================================
# 5. System Architecture — redrawn richly, as good as the Figure 4
#    image: coloured sub-boxes, traffic-light modules, ESP32 badges,
#    the ESP-NOW fan-out. All native shapes.
# =====================================================================
arch = prs.slides[8]
# clear the diagram area but keep heading, line, sub-caption, bullets,
# feedback bar is rebuilt below.
for sh in list(arch.shapes):
    if sh.has_text_frame:
        t = sh.text_frame.text.strip()
        if t.startswith("How the system works"):
            # shorten to one line; the second line is covered by the banner
            tf = sh.text_frame
            for p in list(tf.paragraphs)[1:]:
                p._p.getparent().remove(p._p)
            for p in tf.paragraphs:
                for r in p.runs:
                    r.font.size = Pt(12)
            sh.top = Inches(2.02)
            sh.height = Inches(0.35)
            continue
        if "The work has eight parts" in t:
            sh.top = Inches(6.26)
            sh.height = Inches(0.69)
            continue
        if sh.top < Inches(1.8):
            continue  # heading
        sh._element.getparent().remove(sh._element)
    elif sh.shape_type == 1 and sh.top < Inches(2.0):
        continue  # orange line under the heading
    else:
        sh._element.getparent().remove(sh._element)
# ESP-NOW banner
ban = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, 3.5, 2.45, 6.33, 0.38,
            fill=RGBColor(0xD9, 0xE2, 0xF3), line=F_BLUE_E, lw=1.25)
shape_text(ban, [("ESP-NOW: ambulance ESP32 \u2192 Signal Controller "
                  "+ 3 Vehicle Units", 11, True, DARK)])
# dashed fan-out to the Signal Controller and Vehicle columns
line(arch, 6.67, 2.83, 6.67, 2.89, color=RGBColor(0x2E, 0x75, 0xB6),
     dashed=True)
line(arch, 6.67, 2.89, 11.57, 2.89, color=RGBColor(0x2E, 0x75, 0xB6),
     dashed=True)
arrow(arch, 9.115, 2.89, 9.115, 2.94,
      color=RGBColor(0x2E, 0x75, 0xB6), dashed=True)
arrow(arch, 11.57, 2.89, 11.57, 2.94,
      color=RGBColor(0x2E, 0x75, 0xB6), dashed=True)

COLW, COLH, COLY, GAP = 2.25, 2.75, 3.0, 0.22
COLX = [0.6 + i * (COLW + GAP) for i in range(5)]
headers = ["1  AMBULANCE INPUTS", "2  ON-BOARD COMPUTE",
           "3  SAFETY & DECISIONS", "4  SIGNAL CONTROLLER",
           "5  VEHICLE ADVISORIES"]


def col_frame(idx):
    x = COLX[idx]
    shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x, COLY, COLW, COLH,
          fill=WHITE, line=MIDGREY, lw=1.0)
    hdr = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x, COLY, COLW, 0.38,
                fill=HDR_BG[idx], line=None)
    tf = hdr.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    run(p, headers[idx], 10, bold=True)
    return x


def col_label(x, y, text):
    box, tf = tb(arch, x, y, COLW, 0.18)
    p = para(tf, first=True)
    p.alignment = PP_ALIGN.CENTER
    run(p, text, 9, bold=True)


def subbox(x, y, w, h, fill, edge, lines):
    sh = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x, y, w, h,
               fill=fill, line=edge, lw=1.0)
    # lines may be 3-tuples (text, size, bold) or 4-tuples (+ color)
    norm = [(t, s, b, c) if len(tup) == 4 else (t, s, b, DARK)
            for tup in lines for (t, s, b, *c) in [tup]]
    shape_text(sh, norm)
    return sh


def col_text(x, y, w, h, lines, align=PP_ALIGN.LEFT):
    box, tf = tb(arch, x, y, w, h)
    first = True
    for text, size, bold in lines:
        p = para(tf, first=first)
        first = False
        p.alignment = align
        p.line_spacing = 1.0
        run(p, text, size, bold=bold)
    return box

# --- column 1: Ambulance Inputs ---
x = col_frame(0)
col_label(x, COLY + 0.44, "AMBULANCE HARDWARE")
subbox(x + 0.08, COLY + 0.64, COLW - 0.16, 0.72, F_BLUE, F_BLUE_E, [
    ("GPS/GNSS \u2014 position and time", 9, False),
    ("MPU6050 \u2014 motion / heading", 9, False),
    ("Keypad + toggle \u2014 activation", 9, False),
    ("PIN authentication", 9, False)])
col_label(x, COLY + 1.44, "INDOOR SIMULATOR INPUT")
subbox(x + 0.08, COLY + 1.64, COLW - 0.16, 0.55, WHITE, F_BLUE_E, [
    ("Predefined route: 1,400 m", 9, False),
    ("I1: 400 m \u2022 I2: 800 m", 9, False),
    ("I3: 1,200 m", 9, False)])
subbox(x + 0.08, COLY + 2.25, COLW - 0.16, 0.42, F_GREEN, F_GREEN_E, [
    ("Hardware + simulator", 9, True),
    ("validated separately", 9, False)])
# --- column 2: On-Board Compute ---
x = col_frame(1)
col_label(x, COLY + 0.44, "ON THE AMBULANCE")
subbox(x + 0.08, COLY + 0.64, COLW - 0.16, 0.45, F_GREEN, F_GREEN_E, [
    ("Raspberry Pi", 10, True),
    ("Decision Engine \u2022 planned", 9, False)])
col_text(x + 0.12, COLY + 1.18, COLW - 0.24, 0.85, [
    ("\u2022 Route distance + baseline ETA", 9, False),
    ("\u2022 Simulated vehicle registry", 9, False),
    ("\u2022 Position, speed, heading", 9, False),
    ("\u2022 Junction ETA predictions", 9, False),
    ("\u2022 Random Forest: planned", 9, False)])
subbox(x + 0.08, COLY + 2.25, COLW - 0.16, 0.42, F_PURPLE, F_PURPLE_E, [
    ("Ambulance ESP32", 10, True),
    ("ESP-NOW radio", 9, False)])
# --- column 3: Safety & Decisions ---
x = col_frame(2)
col_label(x, COLY + 0.44, "RULES OVERRIDE AI")
subbox(x + 0.08, COLY + 0.64, COLW - 0.16, 0.80, F_PURPLE, F_PURPLE_E, [
    ("NORMAL", 10, True),
    ("\u2193 MONITOR \u2193 PREPARE", 10, True),
    ("\u2193 ACTIVE \u2193 RELEASE", 10, True),
    ("\u2192 NORMAL", 10, True)])
col_text(x + 0.12, COLY + 1.52, COLW - 0.24, 0.68, [
    ("\u2022 Verify authentication", 9, False),
    ("\u2022 Allow safe phase transitions", 9, False),
    ("\u2022 Validate position freshness", 9, False),
    ("\u2022 Target relevant vehicles", 9, False)])
subbox(x + 0.08, COLY + 2.20, COLW - 0.16, 0.55, F_YELLOW, F_YELLOW_E, [
    ("SAFE FALLBACK", 9, True),
    ("Stale >5s / ACTIVE >45s", 8.5, False),
    ("\u2192 return to NORMAL", 8.5, False)])
# --- column 4: Signal Controller ---
x = col_frame(3)
col_label(x, COLY + 0.44, "REMOTE OUTPUT NODE")
subbox(x + 0.08, COLY + 0.64, COLW - 0.16, 0.42, F_ORANGE, F_ORANGE_E, [
    ("ESP32", 10, True),
    ("Signal Controller", 9, False)])
col_text(x + 0.08, COLY + 1.12, COLW - 0.16, 0.20, [
    ("3 traffic-light modules", 9, True)], align=PP_ALIGN.CENTER)
for i in range(3):
    mx = x + 0.28 + i * 0.62
    shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, mx, COLY + 1.34, 0.42, 0.62,
          fill=RGBColor(0x2F, 0x2F, 0x2F), line=None)
    for j, c in enumerate([RGBColor(0xC0, 0x00, 0x00),
                           RGBColor(0xFF, 0xC0, 0x00),
                           RGBColor(0x70, 0xAD, 0x47)]):
        shape(arch, MSO_SHAPE.OVAL, mx + 0.14, COLY + 1.40 + j * 0.17,
              0.14, 0.14, fill=c, line=None)
dk = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x + 0.08, COLY + 2.02,
           COLW - 0.16, 0.42, fill=RGBColor(0x2F, 0x3E, 0x4E), line=None)
shape_text(dk, [("AMBULANCE", 10, True, RGBColor(0xF2, 0x7D, 0x6B)),
                ("2 scrolling LED matrices", 9, False, WHITE)])
subbox(x + 0.08, COLY + 2.50, COLW - 0.16, 0.23, F_GREEN, F_GREEN_E, [
    ("2 of 3 traffic lights wired", 8.5, True)])
# --- column 5: Vehicle Advisories ---
x = col_frame(4)
col_label(x, COLY + 0.44, "THREE VEHICLE UNITS")
veh = [("V1", "Targeted alert (simulation)"),
       ("V2", "Targeted alert (simulation)"),
       ("V3", "No alert in test scenario")]
vy = COLY + 0.64
for name, detail in veh:
    subbox(x + 0.08, vy, COLW - 0.16, 0.50, RGBColor(0xFD, 0xF0, 0xF0),
           F_PINK_E, [])
    box, tf = tb(arch, x + 0.14, vy + 0.03, 0.5, 0.24)
    p = para(tf, first=True)
    run(p, name, 11, bold=True)
    badge = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x + 0.95, vy + 0.04,
                  1.1, 0.24, fill=RGBColor(0x2F, 0x3E, 0x4E), line=None)
    shape_text(badge, [("ESP32 + OLED", 8, True, WHITE)])
    box, tf = tb(arch, x + 0.14, vy + 0.27, COLW - 0.28, 0.2)
    p = para(tf, first=True)
    p.alignment = PP_ALIGN.CENTER
    run(p, detail, 8.5, color=GREY)
    vy += 0.56
subbox(x + 0.08, vy, COLW - 0.16, 0.42, F_BLUE, F_BLUE_E, [
    ("NO ALERT / PREPARE / IMMEDIATE", 9, True),
    ("Vehicle hardware integration pending", 8.5, False)])
# small solid arrows between columns 1-2, 2-3, 3-4 (logical pipeline).
# No arrow 4->5: the vehicles are reached from the ambulance, not
# through the Signal Controller.
for i in range(3):
    ax = COLX[i] + COLW + 0.01
    shape(arch, MSO_SHAPE.RIGHT_ARROW, ax, COLY + 1.25, 0.2, 0.25,
          fill=DARK, line=None)
# feedback bar
fb = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, 0.6, 5.82, 12.13, 0.38,
           fill=RGBColor(0xD9, 0xE2, 0xF3), line=F_BLUE_E, lw=1.0)
shape_text(fb, [("ACKNOWLEDGEMENTS \u2022 TIMEOUTS \u2022 PASSAGE EVENTS",
                 10.5, True, DARK),
                ("Feedback for monitoring, logging and safe restoration; "
                 "physical end-to-end verification pending", 9, False,
                 GREY)])
print("Architecture redrawn (rich sub-boxes)")


# =====================================================================
# 6. Dataset / Experimental Setup — a flowchart in the same slide,
#    under the bullets.
# =====================================================================
ds = prs.slides[9]
for sh in ds.shapes:
    if sh.has_text_frame and sh.text_frame.text.strip().startswith(
            "\u2192 No external dataset"):
        sh.top = Inches(2.2)
        sh.height = Inches(2.35)
        for pg in sh.text_frame.paragraphs:
            pg.space_after = Pt(4)
            pg.line_spacing = 1.0
            for r in pg.runs:
                r.font.size = Pt(13)
# flowchart: two sources -> Decision Engine (4 scenarios) -> results
src1 = shape(ds, MSO_SHAPE.ROUNDED_RECTANGLE, 0.6, 4.65, 5.9, 0.65,
             fill=F_BLUE, line=F_BLUE_E, lw=1.25)
shape_text(src1, [("SIMULATOR", 11, True, DARK),
                  ("1,400 m route \u2022 I1 400 m \u2022 I2 800 m \u2022 "
                   "I3 1,200 m \u2022 10 m/s \u2022 141 s \u2022 V1, V2, V3",
                   9, False, GREY)])
src2 = shape(ds, MSO_SHAPE.ROUNDED_RECTANGLE, 6.83, 4.65, 5.9, 0.65,
             fill=F_GREEN, line=F_GREEN_E, lw=1.25)
shape_text(src2, [("LIVE HARDWARE LINK", 11, True, DARK),
                  ("Ambulance unit \u2022 Signal Controller \u2022 Vehicle "
                   "units \u2022 ESP-NOW", 9, False, GREY)])
arrow(ds, 3.55, 5.30, 3.55, 5.47)
arrow(ds, 9.78, 5.30, 9.78, 5.47)
line(ds, 3.55, 5.47, 6.67, 5.47)
line(ds, 9.78, 5.47, 6.67, 5.47)
eng = shape(ds, MSO_SHAPE.ROUNDED_RECTANGLE, 2.67, 5.47, 8.0, 0.65,
            fill=F_PURPLE, line=F_PURPLE_E, lw=1.25)
shape_text(eng, [("DECISION ENGINE \u2014 TESTED IN SIMULATION",
                  11, True, DARK),
                 ("4 scenarios: Normal run \u2022 No activation \u2022 "
                  "Stopped ambulance \u2022 Stale data", 9, False, GREY)])
arrow(ds, 6.67, 6.12, 6.67, 6.27)
res = shape(ds, MSO_SHAPE.ROUNDED_RECTANGLE, 0.6, 6.27, 12.13, 0.65,
            fill=BAND, line=ORANGE, lw=1.25)
shape_text(res, [("WHAT THE DATA SHOWS", 11, True, MAROON),
                 ("Passage I1 45 s \u2022 I2 85 s \u2022 I3 125 s \u2022 "
                  "V1/V2 warned, V3 never \u2022 Fallbacks verified "
                  "(stale t=31 s, timeout t=74 s)", 9, False, DARK)])
print("Dataset flowchart added")

# =====================================================================
# 7. Working Prototype -> Implementing Hardware (heading and TOC done)
# =====================================================================
proto = prs.slides[12]
for sh in proto.shapes:
    if sh.has_text_frame and sh.text_frame.text.strip() == "WORKING PROTOTYPE":
        sh.text_frame.paragraphs[0].runs[0].text = "IMPLEMENTING HARDWARE"
print("Prototype renamed")

# =====================================================================
# 8. Timeline — remade as a flowchart (snake flow, status on each
#    phase), in the same native-flow style as the workflow.
# =====================================================================
tl = prs.slides[15]
clear_slide(tl)
# sub-caption
box, tf = tb(tl, 1.26, 2.05, 11.08, 0.4)
run(para(tf, first=True), "Six phases, in order:", 16)
phases = [
    ("Phase 1", "Project start and research", "Done", F_GREEN),
    ("Phase 2", "Simulator core and AI ETA", "Done", F_GREEN),
    ("Phase 3", "Hardware and ESP-NOW", "In progress", F_ORANGE),
    ("Phase 4", "Decision Engine and safety gate", "To do",
     RGBColor(0xE0, 0xE0, 0xE0)),
    ("Phase 5", "Integration and testing", "To do",
     RGBColor(0xE0, 0xE0, 0xE0)),
    ("Phase 6", "Documentation and wrap-up", "To do",
     RGBColor(0xE0, 0xE0, 0xE0)),
]
# row 1: phases 1-3 left -> right (y 2.5)
# row 2: phases 4-6 right -> left (y 3.9)
XS = [0.6, 4.82, 9.03]
PW, PH = 3.7, 1.25
for i, (name, title, status, sfill) in enumerate(phases):
    if i < 3:
        x, y = XS[i], 2.5
    else:
        x, y = XS[5 - i], 3.9
    bx = shape(tl, MSO_SHAPE.ROUNDED_RECTANGLE, x, y, PW, PH,
               fill=F_BLUE if i < 3 else WHITE,
               line=F_BLUE_E if i < 3 else MIDGREY, lw=1.25)
    tf = bx.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    for m in ("margin_left", "margin_right"):
        setattr(tf, m, Inches(0.1))
    for m in ("margin_top", "margin_bottom"):
        setattr(tf, m, Inches(0.03))
    p = para(tf, first=True)
    p.alignment = PP_ALIGN.CENTER
    run(p, name, 10, bold=True, color=GREY)
    p = para(tf)
    p.alignment = PP_ALIGN.CENTER
    run(p, title, 13, bold=True)
    p = para(tf)
    p.alignment = PP_ALIGN.CENTER
    run(p, "\u25cf " + status, 10, bold=True,
        color=RGBColor(0x2E, 0x7D, 0x32) if status == "Done" else
        (ORANGE if status == "In progress" else GREY))
    # status pill (a small coloured bar under the text is the text
    # colour above; keep the box clean)
# arrows along row 1
for i in range(2):
    shape(tl, MSO_SHAPE.RIGHT_ARROW, XS[i] + PW + 0.06, 3.0, 0.4, 0.28,
          fill=ORANGE, line=None)
# down arrow from phase 3 to phase 4
shape(tl, MSO_SHAPE.DOWN_ARROW, 10.68, 3.75, 0.4, 0.15, fill=ORANGE,
      line=None)
# arrows along row 2 (pointing left)
for i in range(2):
    shape(tl, MSO_SHAPE.LEFT_ARROW, XS[i] + PW + 0.06, 4.4, 0.4, 0.28,
          fill=ORANGE, line=None)
# status note
note = shape(tl, MSO_SHAPE.ROUNDED_RECTANGLE, 0.6, 5.5, 12.13, 1.0,
             fill=BAND, line=ORANGE, lw=1.25)
tf = note.text_frame
tf.word_wrap = True
tf.vertical_anchor = MSO_ANCHOR.MIDDLE
for m in ("margin_left", "margin_right"):
    setattr(tf, m, Inches(0.25))
for m in ("margin_top", "margin_bottom"):
    setattr(tf, m, Inches(0.08))
p = para(tf, first=True)
run(p, "Where the work stands now: ", 13, bold=True, color=MAROON)
run(p, "the simulator core is built and tested, and the hardware and "
       "ESP-NOW link are in progress. Integration, evaluation and "
       "testing, then documentation, follow from there.", 13)
print("Timeline remade as a flowchart")

# =====================================================================
# 9. Renumber and save
# =====================================================================
for i, s in enumerate(prs.slides, 1):
    for sh in s.shapes:
        if sh.has_text_frame and sh.text_frame.text.strip().isdigit() \
                and sh.left > Inches(12) and sh.top > Inches(7):
            sh.text_frame.paragraphs[0].runs[0].text = str(i)
prs.save(OUT)
print("slides now:", len(prs.slides))
print("wrote", OUT)
