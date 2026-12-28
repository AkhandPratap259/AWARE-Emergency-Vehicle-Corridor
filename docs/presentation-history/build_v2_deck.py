"""Build the v2 AWARE progress deck.

Base: AWARE_Progress_Presentation_Clean.pptx — the 20-slide deck whose
content is the user's own PDF (AWARE_Progress_Presentation_2.pdf,
uploaded 8 Dec). The ChatGPT-generated deck is NOT used for content.

What v2 adds (user, 8 Dec):
  - The 3 saved things from For_PPT/ are attached IN the deck, drawn
    natively as PowerPoint shapes (not pasted as images):
      1. Figure 2 (Workflow)  -> new slide after Proposed Methodology
      2. Figure 4 (System Architecture) -> the System Architecture
         slide is redrawn natively with the CORRECTED model
         (ambulance -> Signal Controller for decisions AND ambulance
         -> vehicles for advisories, directly; the SC does not relay).
         This is the architecture fix the user deferred on 8 Dec
         ("not now when we draft a new one then") — this is that draft.
      3. Working Prototype slide -> new slide after Result Analysis
         (the two photos with the clean white callout tags, redrawn
         natively; the photos themselves are the real hardware photos).
  - TOC updated with the two new slides. All slides renumbered.
  - "(test mode)" is DROPPED from the drawn figures: the PDF's own
    content says the PIN is the real activation code (0000), so the
    figures now read "PIN verification" / "PIN authentication".
  - Everything else is the PDF's content, unchanged.

Output: AWARE_Progress_Presentation_v2.pptx (22 slides).
Run: python3 build_v2_deck.py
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
SRC = os.path.join(HERE, "AWARE_Progress_Presentation_Clean.pptx")
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v2.pptx")

ORANGE = RGBColor(0xE4, 0x83, 0x12)
MAROON = RGBColor(0xBD, 0x58, 0x2C)
DARK = RGBColor(0x1A, 0x1A, 0x1A)
GREY = RGBColor(0x59, 0x59, 0x59)
MIDGREY = RGBColor(0x8A, 0x8A, 0x8A)
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
TNR = "Times New Roman"
BAND = RGBColor(0xFD, 0xF3, 0xE7)

# figure palette (from the refined figures)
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
    """lines: list of (text, size, bold, color) — centred paragraphs."""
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
        d = ln.makeelement(qn("a:prstDash"), {"val": "dash"})
        ln.append(d)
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


# =====================================================================
# 1. TOC — add the two new slides
# =====================================================================
toc = prs.slides[1]
left_tf = right_tf = None
for sh in toc.shapes:
    if sh.has_text_frame:
        t = sh.text_frame.text
        if "Proposed Methodology" in t:
            left_tf = sh.text_frame
        if "Result Analysis" in t:
            right_tf = sh.text_frame


def insert_after(tf, marker, new_text):
    """Insert a paragraph after the one containing `marker`, copying
    the marker paragraph's run formatting (arrow run + text run)."""
    paras = tf.paragraphs
    idx = next(i for i, p in enumerate(paras) if marker in p.text)
    src = paras[idx]
    new_p = copy.deepcopy(src._p)
    # set the text: first run is the arrow, second run is the label
    runs = new_p.findall(qn("a:r"))
    if len(runs) >= 2:
        runs[1].find(qn("a:t")).text = new_text
    else:
        runs[0].find(qn("a:t")).text = "\u2192 " + new_text
    src._p.addnext(new_p)
    return True


insert_after(left_tf, "Proposed Methodology",
             "Workflow of Proposed Solution")
insert_after(right_tf, "Result Analysis", "Working Prototype")
print("TOC updated")

# =====================================================================
# 2. NEW SLIDE — Figure 2 workflow, drawn natively
#    (inserted after Proposed Methodology, which is slide index 8)
# =====================================================================
ws = prs.slides.add_slide(BLANK)
heading(ws, "WORKFLOW OF PROPOSED SOLUTION")

CX = 6.67          # spine centre
BW, BX = 5.2, 4.07  # process box width / x
# process boxes: (title, detail, fill, edge)
steps = [
    ("1  Authenticated emergency activation",
     "Ambulance keypad + toggle \u2022 PIN verification",
     F_BLUE, F_BLUE_E),
    ("2  Ambulance position and route inputs",
     "Indoor 1,400 m route (I1 400 m, I2 800 m, I3 1,200 m); "
     "outdoor GNSS + MPU6050",
     F_GREEN, F_GREEN_E),
    ("3  Route, ETA and vehicle-state calculation",
     "Conventional ETA \u2022 V1, V2, V3 positions and headings "
     "\u2022 Random Forest ETA: planned",
     F_BLUE, F_BLUE_E),
    ("4  Ambulance-mounted decision engine (Raspberry Pi \u2014 planned)",
     "States: NORMAL \u2192 MONITOR \u2192 PREPARE \u2192 ACTIVE \u2192 RELEASE "
     "\u2022 Conflicts: NO ALERT / PREPARE / IMMEDIATE",
     F_PURPLE, F_PURPLE_E),
]
y = 2.02
for title, detail, fc, ec in steps:
    sh = shape(ws, MSO_SHAPE.ROUNDED_RECTANGLE, BX, y, BW, 0.46,
               fill=fc, line=ec, lw=1.25)
    shape_text(sh, [(title, 10.5, True, DARK),
                    (detail, 8.5, False, GREY)])
    if y > 2.02:
        arrow(ws, CX, y - 0.08, CX, y - 0.01)
    y += 0.54
# diamond 1
dia1 = shape(ws, MSO_SHAPE.DIAMOND, 5.42, y, 2.5, 0.62,
             fill=F_YELLOW, line=F_YELLOW_E, lw=1.25)
shape_text(dia1, [("Authenticated, current", 10, True, DARK),
                  ("and safe to act?", 10, True, DARK)])
arrow(ws, CX, y - 0.08, CX, y - 0.01)
D1Y = y + 0.31  # diamond 1 centre y
# NO branch (left): Reject + Event log
line(ws, 5.42, D1Y, 3.4, D1Y)
arrow(ws, 3.4, D1Y, 3.4, 4.85)
pill(ws, 3.05, D1Y - 0.16, 0.7, 0.32, "NO", F_PINK)
rej = shape(ws, MSO_SHAPE.ROUNDED_RECTANGLE, 2.05, 4.85, 2.7, 0.46,
            fill=F_BLUE, line=F_BLUE_E, lw=1.25)
shape_text(rej, [("Reject priority / safe normal", 10, True, DARK),
                 ("Log invalid, stale or unsafe request", 8.5, False, GREY)])
arrow(ws, 3.4, 5.31, 3.4, 5.39)
log = shape(ws, MSO_SHAPE.ROUNDED_RECTANGLE, 2.05, 5.39, 2.7, 0.56,
            fill=F_GREEN, line=F_GREEN_E, lw=1.25)
shape_text(log, [("Event log and monitoring", 10, True, DARK),
                 ("Commands \u2022 acknowledgements \u2022 timeouts", 8.5,
                  False, GREY),
                 ("\u21ba feeds back to the decision engine", 8.5, False,
                  GREY)])
# YES branch (right): Approved commands
line(ws, 7.92, D1Y, 9.94, D1Y)
arrow(ws, 9.94, D1Y, 9.94, 4.85)
pill(ws, 8.6, D1Y - 0.16, 0.7, 0.32, "YES", F_GREEN)
app = shape(ws, MSO_SHAPE.ROUNDED_RECTANGLE, 8.59, 4.85, 2.7, 0.46,
            fill=F_ORANGE, line=F_ORANGE_E, lw=1.25)
shape_text(app, [("Approved commands via ESP-NOW", 10, True, DARK),
                 ("Ambulance ESP32 \u2192 selected wireless nodes", 8.5,
                  False, GREY)])
arrow(ws, 9.94, 5.31, 9.94, 5.39)
out = shape(ws, MSO_SHAPE.ROUNDED_RECTANGLE, 8.59, 5.39, 2.7, 0.56,
            fill=F_GREEN, line=F_GREEN_E, lw=1.25)
shape_text(out, [("Signal outputs + targeted OLED alerts", 10, True, DARK),
                 ("Signal Controller (1 ESP32 \u2022 3 lights \u2022 2 matrices)",
                  8.5, False, GREY),
                 ("V1\u2013V3: ESP32 + OLED each", 8.5, False, GREY)])
# diamond 2 (Passage confirmed?) — fed by the Signal outputs box
line(ws, 9.94, 5.95, 9.94, 6.0)
line(ws, 9.94, 6.0, CX, 6.0)
arrow(ws, CX, 6.0, CX, 6.08)
dia2 = shape(ws, MSO_SHAPE.DIAMOND, 5.42, 6.08, 2.5, 0.62,
             fill=F_YELLOW, line=F_YELLOW_E, lw=1.25)
shape_text(dia2, [("Passage confirmed?", 10, True, DARK),
                  ("Simulated exit crossing", 8.5, False, GREY)])
D2Y = 6.08 + 0.31
# outcomes, flanking diamond 2
line(ws, 5.42, D2Y, 4.4, D2Y)
arrow(ws, 4.4, D2Y, 4.42, D2Y)
pill(ws, 4.55, D2Y - 0.16, 0.7, 0.32, "NO", F_PINK)
cont = shape(ws, MSO_SHAPE.ROUNDED_RECTANGLE, 1.7, D2Y - 0.21, 2.7, 0.42,
             fill=F_BLUE, line=F_BLUE_E, lw=1.25)
shape_text(cont, [("Continue / fail safely", 10, True, DARK),
                  ("Stale >5s or ACTIVE >45s \u2192 NORMAL", 8.5, False,
                   GREY)])
line(ws, 7.92, D2Y, 9.0, D2Y)
arrow(ws, 9.0, D2Y, 8.98, D2Y)
pill(ws, 8.15, D2Y - 0.16, 0.7, 0.32, "YES", F_GREEN)
rel = shape(ws, MSO_SHAPE.ROUNDED_RECTANGLE, 9.0, D2Y - 0.21, 2.7, 0.42,
            fill=F_GREEN, line=F_GREEN_E, lw=1.25)
shape_text(rel, [("RELEASE \u2192 NORMAL", 10, True, DARK),
                 ("Log and advance corridor", 8.5, False, GREY)])
print("workflow slide drawn")

# =====================================================================
# 3. System Architecture slide — redraw natively (Figure 4, corrected)
#    (slide index 9 in the original deck)
# =====================================================================
arch = prs.slides[9]
# delete the old diagram: 4 boxes, 3 arrow pictures, caption, "Every
# link" line. Keep the heading, the orange line and the 2-bullet box.
keep_names = set()
for sh in list(arch.shapes):
    if sh.name.startswith("Rounded Rectangle") and sh.top < Inches(4.5):
        sh._element.getparent().remove(sh._element)
    elif sh.shape_type == 13:  # the 3 arrow pictures
        sh._element.getparent().remove(sh._element)
    elif sh.has_text_frame:
        t = sh.text_frame.text.strip()
        if t.startswith("How the system works"):
            sh._element.getparent().remove(sh._element)
        elif t.startswith("Every link between units"):
            sh._element.getparent().remove(sh._element)
# move the 2-bullet box to the bottom (anchor top, tight spacing, so
# the last line stays clear of the footer bar)
for sh in arch.shapes:
    if sh.has_text_frame and "The work has eight parts" in sh.text_frame.text:
        sh.top = Inches(6.12)
        sh.height = Inches(0.83)
        tf = sh.text_frame
        tf.vertical_anchor = MSO_ANCHOR.TOP
        tf.margin_top = Inches(0.02)
        tf.margin_bottom = Inches(0.02)
        for pg in tf.paragraphs:
            pg.space_after = Pt(5)
            pg.line_spacing = 1.05
            for r in pg.runs:
                r.font.size = Pt(10.5)

# sub-caption (2 lines)
box, tf = tb(arch, 1.26, 2.02, 11.08, 0.55)
p = para(tf, first=True)
run(p, "How the system works \u2014 the ambulance sends decisions to the "
       "Signal Controller and advisories to the vehicles, directly over "
       "ESP-NOW.", 13)
p = para(tf)
run(p, "Every link is wireless; no USB between units, no Wi-Fi link.",
    13, color=GREY)
# ESP-NOW banner
ban = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, 3.5, 2.55, 6.33, 0.38,
            fill=RGBColor(0xD9, 0xE2, 0xF3), line=F_BLUE_E, lw=1.25)
shape_text(ban, [("ESP-NOW: ambulance ESP32 \u2192 Signal Controller "
                  "+ 3 Vehicle Units", 11, True, DARK)])
# dashed ESP-NOW fan-out: banner -> Signal Controller + Vehicle columns
line(arch, 6.67, 2.93, 6.67, 2.99, color=RGBColor(0x2E, 0x75, 0xB6),
     dashed=True)
line(arch, 6.67, 2.99, 11.57, 2.99, color=RGBColor(0x2E, 0x75, 0xB6),
     dashed=True)
arrow(arch, 9.115, 2.99, 9.115, 3.04,
      color=RGBColor(0x2E, 0x75, 0xB6), dashed=True)
arrow(arch, 11.57, 2.99, 11.57, 3.04,
      color=RGBColor(0x2E, 0x75, 0xB6), dashed=True)

COLW, COLH, COLY, GAP = 2.25, 2.6, 3.05, 0.22
COLX = [0.6 + i * (COLW + GAP) for i in range(5)]
headers = ["1  AMBULANCE INPUTS", "2  ON-BOARD COMPUTE",
           "3  SAFETY & DECISIONS", "4  SIGNAL CONTROLLER",
           "5  VEHICLE ADVISORIES"]


def column(idx, body_lines, header_fill):
    x = COLX[idx]
    body = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x, COLY, COLW, COLH,
                 fill=WHITE, line=MIDGREY, lw=1.0)
    hdr = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x, COLY, COLW, 0.38,
                fill=header_fill, line=None)
    try:
        hdr.adjustments[0] = 0.12
    except Exception:
        pass
    tf = hdr.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    run(p, headers[idx], 10, bold=True)
    box, tf = tb(arch, x + 0.08, COLY + 0.46, COLW - 0.16, COLH - 0.52)
    first = True
    for text, size, bold in body_lines:
        p = para(tf, first=first)
        first = False
        p.alignment = PP_ALIGN.LEFT
        p.line_spacing = 1.0
        run(p, text, size, bold=bold)
    return body


column(0, [
    ("GPS/GNSS \u2014 position and time", 9, False),
    ("MPU6050 \u2014 motion / heading", 9, False),
    ("Keypad + toggle \u2014 activation", 9, False),
    ("PIN authentication", 9, False),
    ("Indoor route: 1,400 m", 9, False),
    ("I1 400 m \u2022 I2 800 m \u2022 I3 1,200 m", 9, False),
    ("Hardware + simulator", 9, True),
    ("validated separately", 9, False),
], HDR_BG[0])
column(1, [
    ("Raspberry Pi", 9.5, True),
    ("Decision Engine \u2022 planned", 9, False),
    ("Route distance + baseline ETA", 9, False),
    ("Simulated vehicle registry", 9, False),
    ("Position, speed, heading", 9, False),
    ("Junction ETA predictions", 9, False),
    ("Random Forest: planned", 9, False),
    ("Ambulance ESP32", 9.5, True),
    ("ESP-NOW radio", 9, False),
], HDR_BG[1])
column(2, [
    ("NORMAL \u2193 MONITOR \u2193 PREPARE", 9, True),
    ("\u2193 ACTIVE \u2193 RELEASE \u2192 NORMAL", 9, True),
    ("Verify authentication", 9, False),
    ("Allow safe phase transitions", 9, False),
    ("Validate position freshness", 9, False),
    ("Target relevant vehicles", 9, False),
    ("SAFE FALLBACK", 9, True),
    ("Stale >5s / ACTIVE >45s", 9, False),
    ("\u2192 return to NORMAL", 9, False),
], HDR_BG[2])
# column 4: ESP32 + 3 traffic-light modules + LED matrices + wired note
x4 = COLX[3]
shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x4, COLY, COLW, COLH,
      fill=WHITE, line=MIDGREY, lw=1.0)
hdr = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, x4, COLY, COLW, 0.38,
            fill=HDR_BG[3], line=None)
tf = hdr.text_frame
tf.word_wrap = True
tf.vertical_anchor = MSO_ANCHOR.MIDDLE
p = tf.paragraphs[0]
p.alignment = PP_ALIGN.CENTER
run(p, headers[3], 10, bold=True)
box, tf = tb(arch, x4 + 0.08, COLY + 0.46, COLW - 0.16, 0.35)
p = para(tf, first=True)
p.alignment = PP_ALIGN.CENTER
run(p, "ESP32", 11, bold=True)
p = para(tf)
p.alignment = PP_ALIGN.CENTER
run(p, "Signal Controller", 9, color=GREY)
# 3 small traffic-light modules
for i in range(3):
    mx = x4 + 0.28 + i * 0.62
    shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, mx, COLY + 0.95, 0.42, 0.72,
          fill=RGBColor(0x2F, 0x2F, 0x2F), line=None)
    for j, c in enumerate([RGBColor(0xC0, 0x00, 0x00),
                           RGBColor(0xFF, 0xC0, 0x00),
                           RGBColor(0x70, 0xAD, 0x47)]):
        shape(arch, MSO_SHAPE.OVAL, mx + 0.14, COLY + 1.03 + j * 0.2,
              0.14, 0.14, fill=c, line=None)
box, tf = tb(arch, x4 + 0.08, COLY + 1.78, COLW - 0.16, 0.75)
p = para(tf, first=True)
p.alignment = PP_ALIGN.CENTER
run(p, "2 scrolling LED matrices", 9, bold=True)
p = para(tf)
p.alignment = PP_ALIGN.CENTER
run(p, "\u2014 AMBULANCE \u2014", 9, color=GREY)
p = para(tf)
p.alignment = PP_ALIGN.CENTER
run(p, "2 of 3 traffic lights wired", 9, False)
column(4, [
    ("V1  ESP32 + OLED", 9.5, True),
    ("Targeted alert (simulation)", 9, False),
    ("V2  ESP32 + OLED", 9.5, True),
    ("Targeted alert (simulation)", 9, False),
    ("V3  ESP32 + OLED", 9.5, True),
    ("No alert in test scenario", 9, False),
    ("NO ALERT / PREPARE / IMMEDIATE", 9, True),
    ("Vehicle hardware integration pending", 9, False),
], HDR_BG[4])
# small solid arrows between columns 1-2, 2-3, 3-4 (logical pipeline).
# No arrow 4->5: the vehicles are reached from the ambulance, not
# through the Signal Controller.
for i in range(3):
    ax = COLX[i] + COLW + 0.01
    ar = shape(arch, MSO_SHAPE.RIGHT_ARROW, ax, COLY + 1.2, 0.2, 0.25,
               fill=DARK, line=None)
# feedback bar
fb = shape(arch, MSO_SHAPE.ROUNDED_RECTANGLE, 0.6, 5.68, 12.13, 0.40,
           fill=RGBColor(0xD9, 0xE2, 0xF3), line=F_BLUE_E, lw=1.0)
shape_text(fb, [("ACKNOWLEDGEMENTS \u2022 TIMEOUTS \u2022 PASSAGE EVENTS",
                 10.5, True, DARK),
                ("Feedback for monitoring, logging and safe restoration; "
                 "physical end-to-end verification pending", 9, False,
                 GREY)])
print("architecture slide redrawn")

# =====================================================================
# 4. NEW SLIDE — Working Prototype (photos + native callout tags)
#    (inserted after Result Analysis, slide index 13)
# =====================================================================
ps = prs.slides.add_slide(BLANK)
heading(ps, "WORKING PROTOTYPE")
box, tf = tb(ps, 1.26, 2.02, 11.08, 0.35)
run(para(tf, first=True),
    "The two units, working together \u2014 the ambulance sends its "
    "position, the junction responds.", 14, color=GREY)

PHOTO_Y, PHOTO_H = 3.05, 2.0
AMB_W = PHOTO_H * 848 / 439
JUN_W = PHOTO_H * 645 / 411
GAP = 0.85
X0 = (13.33 - (AMB_W + GAP + JUN_W)) / 2
AMB_X, JUN_X = X0, X0 + AMB_W + GAP
ps.shapes.add_picture(os.path.join(HERE, "ambulance_unit_v3.jpg"),
                      Inches(AMB_X), Inches(PHOTO_Y),
                      Inches(AMB_W), Inches(PHOTO_H))
ps.shapes.add_picture(os.path.join(HERE, "junction_unit_v3.jpg"),
                      Inches(JUN_X), Inches(PHOTO_Y),
                      Inches(JUN_W), Inches(PHOTO_H))


def pt(photo_x, photo_w, fx, fy):
    return (photo_x + fx * photo_w, PHOTO_Y + fy * PHOTO_H)


def tag(slide, x, y, w, h, text, tx, ty):
    sh = shape(slide, MSO_SHAPE.ROUNDED_RECTANGLE, x, y, w, h,
               fill=WHITE, line=ORANGE, lw=1.5)
    try:
        sh.adjustments[0] = 0.18
    except Exception:
        pass
    shape_text(sh, [(text, 11, True, DARK)])
    return sh


def tag_arrow(slide, x1, y1, x2, y2):
    arrow(slide, x1, y1, x2, y2, color=ORANGE, width=1.75)
    shape(slide, MSO_SHAPE.OVAL, x2 - 0.045, y2 - 0.045, 0.09, 0.09,
          fill=ORANGE, line=None)


# ESP-NOW arrow between the photos, label centred in the gap above it
ar = shape(ps, MSO_SHAPE.RIGHT_ARROW,
           AMB_X + AMB_W + 0.05, PHOTO_Y + PHOTO_H / 2 - 0.18,
           GAP - 0.1, 0.36, fill=ORANGE, line=None)
box, tf = tb(ps, AMB_X + AMB_W, PHOTO_Y + PHOTO_H / 2 - 0.72,
             GAP, 0.3)
tf.margin_left = Inches(0)
tf.margin_right = Inches(0)
p = para(tf, first=True)
p.alignment = PP_ALIGN.CENTER
run(p, "ESP-NOW", 10, bold=True, color=ORANGE)

# top tags (arrows point down)
tag(ps, 2.2, 2.45, 1.4, 0.55, "OLED Display",
    *pt(AMB_X, AMB_W, 0.035, 0.30))
tag_arrow(ps, 2.9, 3.0, *pt(AMB_X, AMB_W, 0.035, 0.30))
tag(ps, 3.9, 2.45, 1.9, 0.55, "GPS Module & Antenna",
    *pt(AMB_X, AMB_W, 0.27, 0.30))
tag_arrow(ps, 4.85, 3.0, *pt(AMB_X, AMB_W, 0.27, 0.30))
tag(ps, 7.85, 2.45, 2.3, 0.55, "Traffic Light \u2014 GREEN ON",
    *pt(JUN_X, JUN_W, 0.475, 0.36))
tag_arrow(ps, 9.0, 3.0, *pt(JUN_X, JUN_W, 0.475, 0.36))
# bottom tags (arrows point up)
tag(ps, 2.3, 5.15, 1.3, 0.55, "Jumper Wires",
    *pt(AMB_X, AMB_W, 0.14, 0.72))
tag_arrow(ps, 2.95, 5.15, *pt(AMB_X, AMB_W, 0.14, 0.72))
tag(ps, 4.3, 5.15, 1.9, 0.55, "MPU6050 \u2014 IMU",
    *pt(AMB_X, AMB_W, 0.61, 0.53))
tag_arrow(ps, 5.25, 5.15, *pt(AMB_X, AMB_W, 0.61, 0.53))
tag(ps, 7.4, 5.15, 2.1, 0.55, "ESP32 \u2014 Signal Controller",
    *pt(JUN_X, JUN_W, 0.48, 0.72))
tag_arrow(ps, 8.45, 5.15, *pt(JUN_X, JUN_W, 0.48, 0.72))
tag(ps, 9.4, 5.15, 1.55, 0.55, "LED Matrices x2",
    *pt(JUN_X, JUN_W, 0.70, 0.58))
tag_arrow(ps, 10.17, 5.15, *pt(JUN_X, JUN_W, 0.70, 0.58))
# captions
box, tf = tb(ps, AMB_X, 5.8, AMB_W, 0.55)
run(para(tf, first=True), "Ambulance Unit", 15, bold=True)
run(para(tf), "GPS locked \u2014 position going out by ESP-NOW", 12.5,
    color=GREY)
box, tf = tb(ps, JUN_X, 5.8, JUN_W, 0.55)
run(para(tf, first=True), "Junction Unit", 15, bold=True)
run(para(tf), "Green ON for the ambulance \u2014 message scrolling on the "
    "matrices", 12.5, color=GREY)
# "What this proves" band — title on line 1, the three checks on line 2
band = shape(ps, MSO_SHAPE.RECTANGLE, 0.6, 6.45, 12.13, 0.55,
             fill=BAND, line=None)
box, tf = tb(ps, 0.9, 6.48, 11.5, 0.5)
p = para(tf, first=True)
run(p, "What this proves:", 13, bold=True, color=MAROON)
p = para(tf)
run(p, "\u2713 ", 12, bold=True, color=ORANGE, font="Arial")
run(p, "The ambulance\u2019s position reaches the junction   ", 12)
run(p, "\u2713 ", 12, bold=True, color=ORANGE, font="Arial")
run(p, "The junction turns green for the ambulance   ", 12)
run(p, "\u2713 ", 12, bold=True, color=ORANGE, font="Arial")
run(p, "Drivers see the message on the LED matrices", 12)
print("prototype slide drawn")

# =====================================================================
# 5. Reorder: workflow after Methodology (index 8), prototype after
#    Result Analysis (index 13). The two new slides were appended at
#    the end (indices 20 and 21).
# =====================================================================
sldIdLst = prs.slides._sldIdLst
ids = list(sldIdLst)
# ids[20] = workflow, ids[21] = prototype
order = ids[:9] + [ids[20]] + ids[9:14] + [ids[21]] + ids[14:20]
for el in list(sldIdLst):
    sldIdLst.remove(el)
for el in order:
    sldIdLst.append(el)
print("slides now:", len(prs.slides))

# =====================================================================
# 6. Renumber (the Thank You slide keeps only "THANK YOU.")
# =====================================================================
for i, s in enumerate(prs.slides, 1):
    if s.shapes and len(s.shapes) == 1:
        t = s.shapes[0].text_frame.text.strip() if s.shapes[0].has_text_frame else ""
        if t.startswith("THANK YOU"):
            continue
    # remove any old number box, then add the right one
    for sh in list(s.shapes):
        if sh.has_text_frame and sh.text_frame.text.strip().isdigit() \
                and sh.left > Inches(12) and sh.top > Inches(7):
            sh._element.getparent().remove(sh._element)
    slide_number(s, i)

prs.save(OUT)
print("wrote", OUT)
