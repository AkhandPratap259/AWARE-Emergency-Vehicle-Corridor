"""Build the v5 AWARE progress deck (from v4, 19 slides -> 19 slides).

v4 already carries the PowerPoint-native drawing fixes (explicit LR
table borders; the dashed ESP-NOW arrows redrawn with the dash
before the arrowhead).

v5 replaces ONE slide — Preliminary Results (slide 12) — with the
updated design the user sent as an image on 8 Dec 2026 ("you can
draw this updated one"). It is drawn natively with PowerPoint
shapes, not pasted as an image, and not generated as a picture:
every element is a shape, a text box, or a connector, so the PDF
and the PPTX show the same visual.

The design (from the image):
  - Top bar in three segments (dark navy / bright teal / grey).
  - Kicker "AWARE / PRELIMINARY RESULTS", title "How the emergency
    corridor progressed", subtitle with the route and junctions.
  - Left card: the passage-milestone chart. Route position (m)
    against simulation time (s). Three logged passages — I1 45 s at
    400 m, I2 85 s at 800 m, I3 125 s at 1,200 m — joined by a teal
    line, with "+40 s" pills between them (45 -> 85 and 85 -> 125).
  - Right card (dark navy): Safety & advisory checks — 0 unsafe
    transitions, V1 + V2 alerted, V3 not alerted, safe fallbacks
    (stopped ambulance, stale-position updates).
  - Bottom bar: "SIMULATION ONLY — Points represent logged
    junction passages; connecting line indicates order, not
    measured intermediate samples. FIG. 01".

All numbers are the verified simulator data (19 Nov test log:
passages I1 45 s, I2 85 s, I3 125 s; unsafe outcomes 0; V3 NO
ALERT throughout; fallbacks stale t=31 s, timeout t=74 s). The
"+40 s" gaps are plain arithmetic (85-45, 125-85). The "SIMULATION
ONLY" note is the image's own honest caveat, kept word for word.

This slide deliberately does NOT use the Retrospect template's
Times New Roman / maroon footer: the user's image is a modern
sans design (Calibri), and a full-slide white background hides
the master's footer bar so the slide looks exactly like the
image. The other 18 slides keep the template.

Output: AWARE_Progress_Presentation_v5.pptx (19 slides).
Run: python3 build_v5_deck.py
"""
import shutil
import os
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.enum.shapes import MSO_SHAPE, MSO_CONNECTOR
from pptx.oxml.ns import qn

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "AWARE_Progress_Presentation_v4.pptx")
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v5.pptx")

NAVY = RGBColor(0x0F, 0x2B, 0x3D)
TEAL = RGBColor(0x0E, 0x7C, 0x86)
TEAL_BRIGHT = RGBColor(0x0E, 0xA5, 0xC0)
ORANGE = RGBColor(0xF5, 0x82, 0x20)
MINT = RGBColor(0x7F, 0xE3, 0xC8)
GREEN_DOT = RGBColor(0x2E, 0xCC, 0x71)
GREY_DOT = RGBColor(0x8A, 0x9B, 0xA8)
GREY_TEXT = RGBColor(0x5A, 0x6B, 0x7A)
GREY_LIGHT = RGBColor(0x8A, 0x9B, 0xA8)
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
CARD_BORDER = RGBColor(0xD5, 0xDE, 0xE6)
BOTTOM_FILL = RGBColor(0xEA, 0xF2, 0xF8)
PILL_NAVY = RGBColor(0x1E, 0x4A, 0x5A)
PILL_TEAL = RGBColor(0xD9, 0xEF, 0xEA)
HALO = RGBColor(0xBF, 0xE8, 0xE0)
GRID = RGBColor(0xD5, 0xDE, 0xE6)
GRID_V = RGBColor(0xE8, 0xEE, 0xF2)
DIVIDER = RGBColor(0x33, 0x56, 0x6B)
TOP_GREY = RGBColor(0xCB, 0xD5, 0xDD)
FONT = "Calibri"

shutil.copy(SRC, OUT)
prs = Presentation(OUT)
# Preliminary Results is slide 12 (index 11) in v4.
s = prs.slides[11]
for sh in list(s.shapes):
    sh._element.getparent().remove(sh._element)


def tb(x, y, w, h, anchor=MSO_ANCHOR.TOP):
    box = s.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = box.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    for m in ("margin_left", "margin_right", "margin_top", "margin_bottom"):
        setattr(tf, m, Inches(0.0))
    return box, tf


def para(tf, first=False):
    return tf.paragraphs[0] if first else tf.add_paragraph()


def run(p, text, size, bold=False, color=NAVY, font=FONT):
    r = p.add_run()
    r.text = text
    r.font.size = Pt(size)
    r.font.bold = bold
    r.font.color.rgb = color
    r.font.name = font
    return r


def rect(x, y, w, h, fill=None, line=None, lw=1.0, shape=MSO_SHAPE.RECTANGLE,
         adj=None):
    sh = s.shapes.add_shape(shape, Inches(x), Inches(y), Inches(w),
                            Inches(h))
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
    if adj is not None:
        try:
            sh.adjustments[0] = adj
        except Exception:
            pass
    return sh


def text_in(sh, lines, anchor=MSO_ANCHOR.MIDDLE, align=PP_ALIGN.CENTER):
    tf = sh.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    for m in ("margin_left", "margin_right"):
        setattr(tf, m, Inches(0.04))
    for m in ("margin_top", "margin_bottom"):
        setattr(tf, m, Inches(0.01))
    for i, (text, size, bold, color) in enumerate(lines):
        p = para(tf, first=(i == 0))
        p.alignment = align
        p.line_spacing = 1.0
        run(p, text, size, bold=bold, color=color)
    return tf


def hline(x1, x2, y, color=GRID, width=1.0, dashed=False):
    cn = s.shapes.add_connector(MSO_CONNECTOR.STRAIGHT,
                                Inches(x1), Inches(y), Inches(x2),
                                Inches(y))
    cn.line.color.rgb = color
    cn.line.width = Pt(width)
    if dashed:
        ln = cn.line._get_or_add_ln()
        ln.append(ln.makeelement(qn("a:prstDash"), {"val": "dash"}))
    cn.shadow.inherit = False
    return cn


def vline(x, y1, y2, color=GRID, width=1.0, dashed=False):
    cn = s.shapes.add_connector(MSO_CONNECTOR.STRAIGHT,
                                Inches(x), Inches(y1), Inches(x),
                                Inches(y2))
    cn.line.color.rgb = color
    cn.line.width = Pt(width)
    if dashed:
        ln = cn.line._get_or_add_ln()
        ln.append(ln.makeelement(qn("a:prstDash"), {"val": "dash"}))
    cn.shadow.inherit = False
    return cn


def diag(x1, y1, x2, y2, color, width):
    cn = s.shapes.add_connector(MSO_CONNECTOR.STRAIGHT,
                                Inches(x1), Inches(y1), Inches(x2),
                                Inches(y2))
    cn.line.color.rgb = color
    cn.line.width = Pt(width)
    cn.shadow.inherit = False
    return cn


# -----------------------------------------------------------------
# Background: full-slide white, hiding the master's footer bar.
# -----------------------------------------------------------------
rect(0, 0, 13.33, 7.5, fill=WHITE)
# Top bar, three segments.
rect(0, 0, 5.33, 0.09, fill=NAVY)
rect(5.33, 0, 3.0, 0.09, fill=TEAL_BRIGHT)
rect(8.33, 0, 5.0, 0.09, fill=TOP_GREY)

# Orange vertical bar + kicker + title + subtitle.
rect(0.52, 0.42, 0.09, 0.80, fill=ORANGE,
     shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.5)
box, tf = tb(0.86, 0.55, 7.0, 0.3)
run(para(tf, first=True), "AWARE  /  PRELIMINARY RESULTS", 12, bold=True,
    color=TEAL)
box, tf = tb(0.86, 0.88, 11.5, 0.65)
run(para(tf, first=True), "How the emergency corridor progressed", 30,
    bold=True, color=NAVY)
box, tf = tb(0.86, 1.50, 11.5, 0.35)
run(para(tf, first=True),
    "Simulation milestones  \u2022  1,400 m route  \u2022  three successive "
    "intersections", 14, color=GREY_TEXT)

# -----------------------------------------------------------------
# Left card (chart) and right card (dark navy).
# -----------------------------------------------------------------
rect(0.55, 1.77, 9.50, 4.95, fill=WHITE, line=CARD_BORDER, lw=1.25,
     shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.04)
rect(10.26, 1.77, 2.60, 4.95, fill=NAVY,
     shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.04)

# ---- chart geometry ----
# plot area: x 1.51..9.53 (time 0..140 s), y 2.55..6.20 (pos 1400..0 m)
def X(t):
    return 1.51 + (t / 140.0) * (9.53 - 1.51)


def Y(p):
    return 6.20 - (p / 1400.0) * (6.20 - 2.55)


# card title + legend
box, tf = tb(0.91, 2.03, 5.5, 0.3)
run(para(tf, first=True), "CONFIRMED PASSAGE MILESTONES", 13, bold=True)
rect(8.55, 2.10, 0.12, 0.12, fill=ORANGE, shape=MSO_SHAPE.OVAL)
box, tf = tb(8.72, 2.03, 1.2, 0.3)
run(para(tf, first=True), "Passage event", 11, color=GREY_TEXT)
# y-axis label
box, tf = tb(1.51, 2.30, 2.5, 0.25)
run(para(tf, first=True), "ROUTE POSITION (m)", 10, bold=True,
    color=GREY_TEXT)
# vertical gridlines (faint, at each x tick)
for t in (0, 20, 40, 60, 80, 100, 120, 140):
    vline(X(t), 2.55, 6.20, color=GRID_V, width=0.75)
# horizontal gridlines (dashed) + y values
for p, lab in ((1400, "1,400"), (1200, "1,200"), (800, "800"),
               (400, "400")):
    hline(1.51, 9.53, Y(p), color=GRID, width=1.0, dashed=True)
    box, tf = tb(0.91, Y(p) - 0.125, 0.49, 0.25)
    pp = para(tf, first=True)
    pp.alignment = PP_ALIGN.RIGHT
    run(pp, lab, 12, color=GREY_TEXT)
# x-axis (solid) + 0 label
hline(1.51, 9.53, 6.20, color=GRID, width=1.0)
box, tf = tb(0.91, 6.20 - 0.125, 0.49, 0.25)
pp = para(tf, first=True)
pp.alignment = PP_ALIGN.RIGHT
run(pp, "0", 12, color=GREY_TEXT)
# x values
for t in (0, 20, 40, 60, 80, 100, 120, 140):
    box, tf = tb(X(t) - 0.25, 6.28, 0.5, 0.25)
    pp = para(tf, first=True)
    pp.alignment = PP_ALIGN.CENTER
    run(pp, str(t), 12, color=GREY_TEXT)
# x-axis label
box, tf = tb(3.5, 6.56, 4.0, 0.16)
pp = para(tf, first=True)
pp.alignment = PP_ALIGN.CENTER
run(pp, "SIMULATION TIME (seconds)", 10, bold=True, color=GREY_TEXT)

# the three passage points
PTS = [(45, 400), (85, 800), (125, 1200)]
# teal line: light halo underneath, darker line on top
for (t1, p1), (t2, p2) in zip(PTS, PTS[1:]):
    diag(X(t1), Y(p1), X(t2), Y(p2), HALO, 5.0)
for (t1, p1), (t2, p2) in zip(PTS, PTS[1:]):
    diag(X(t1), Y(p1), X(t2), Y(p2), TEAL, 2.5)
# dashed vertical drops from each point to the x-axis
for t, p in PTS:
    vline(X(t), Y(p), 6.20, color=GREY_LIGHT, width=1.0, dashed=True)
# markers: orange target (outer ring, white middle, orange centre)
for t, p in PTS:
    cx, cy = X(t), Y(p)
    rect(cx - 0.17, cy - 0.17, 0.34, 0.34, fill=ORANGE,
         shape=MSO_SHAPE.OVAL)
    rect(cx - 0.11, cy - 0.11, 0.22, 0.22, fill=WHITE,
         shape=MSO_SHAPE.OVAL)
    rect(cx - 0.055, cy - 0.055, 0.11, 0.11, fill=ORANGE,
         shape=MSO_SHAPE.OVAL)


def callout(x, y, w, h, badge, big, small):
    rect(x, y, w, h, fill=WHITE, line=CARD_BORDER, lw=1.0,
         shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.08)
    b = rect(x + 0.10, y + 0.09, 0.35, 0.28, fill=TEAL,
             shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.25)
    text_in(b, [(badge, 10, True, WHITE)])
    box, tf = tb(x + 0.50, y + 0.07, w - 0.55, 0.32)
    run(para(tf, first=True), big, 16, bold=True, color=NAVY)
    box, tf = tb(x + 0.10, y + 0.41, w - 0.20, 0.25)
    run(para(tf, first=True), small, 10, color=GREY_TEXT)


callout(2.47, 4.11, 1.64, 0.68, "I1", "45 s", "400 m on route")
callout(5.21, 3.13, 1.56, 0.62, "I2", "85 s", "800 m on route")
callout(7.97, 2.24, 1.46, 0.62, "I3", "125 s", "1,200 m on route")


def pill40(x, y):
    p = rect(x, y, 0.79, 0.26, fill=PILL_TEAL,
             shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.5)
    text_in(p, [("+40 s", 11, True, TEAL)])


pill40(4.84, 4.58)
pill40(7.03, 3.54)

# -----------------------------------------------------------------
# Right card: Safety & advisory checks.
# -----------------------------------------------------------------
RX = 10.40
RW = 2.32
p = rect(RX, 1.98, 1.85, 0.32, fill=PILL_NAVY,
         shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.5)
text_in(p, [("TESTED IN SIMULATION", 9, True, WHITE)])
box, tf = tb(RX, 2.34, 2.40, 0.65)
run(para(tf, first=True), "Safety & advisory", 16, bold=True, color=WHITE)
run(para(tf), "checks", 16, bold=True, color=WHITE)
rect(RX, 3.08, RW, 0.012, fill=DIVIDER)
# big 0 + unsafe transitions
box, tf = tb(RX, 3.22, 0.55, 0.65)
run(para(tf, first=True), "0", 40, bold=True, color=MINT)
box, tf = tb(RX + 0.60, 3.26, 1.72, 0.30)
run(para(tf, first=True), "unsafe transitions", 11, bold=True, color=WHITE)
box, tf = tb(RX + 0.60, 3.56, 1.72, 0.30)
run(para(tf, first=True), "reported in test scenarios", 8.5,
    color=GREY_LIGHT)
rect(RX, 4.00, RW, 0.012, fill=DIVIDER)
# V1+V2 alerted / V3 not alerted
rect(RX, 4.20, 0.16, 0.16, fill=GREEN_DOT, shape=MSO_SHAPE.OVAL)
box, tf = tb(RX + 0.25, 4.16, 1.95, 0.30)
run(para(tf, first=True), "V1 + V2 alerted", 13, bold=True, color=WHITE)
rect(RX, 4.60, 0.16, 0.16, fill=GREY_DOT, shape=MSO_SHAPE.OVAL)
box, tf = tb(RX + 0.25, 4.56, 1.95, 0.30)
run(para(tf, first=True), "V3 not alerted", 13, bold=True, color=WHITE)
rect(RX, 5.00, RW, 0.012, fill=DIVIDER)
# safe fallbacks
box, tf = tb(RX, 5.12, RW, 0.25)
run(para(tf, first=True), "SAFE FALLBACKS", 10, bold=True, color=TEAL)
box, tf = tb(RX, 5.42, RW, 0.30)
run(para(tf, first=True), "Stopped ambulance", 13, bold=True, color=WHITE)
box, tf = tb(RX, 5.74, RW, 0.30)
run(para(tf, first=True), "Stale-position updates", 13, bold=True,
    color=WHITE)
box, tf = tb(RX, 6.10, RW, 0.50)
run(para(tf, first=True),
    "Both trigger safe release in the simulation", 10,
    color=GREY_LIGHT)

# -----------------------------------------------------------------
# Bottom bar: SIMULATION ONLY.
# -----------------------------------------------------------------
rect(0.55, 6.93, 12.31, 0.41, fill=BOTTOM_FILL,
     shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.12)
rect(0.68, 7.02, 0.06, 0.24, fill=ORANGE,
     shape=MSO_SHAPE.ROUNDED_RECTANGLE, adj=0.5)
box, tf = tb(0.86, 6.99, 1.60, 0.30)
run(para(tf, first=True), "SIMULATION ONLY", 11, bold=True, color=NAVY)
box, tf = tb(2.55, 6.99, 9.30, 0.30)
run(para(tf, first=True),
    "Points represent logged junction passages; connecting line "
    "indicates order, not measured intermediate samples.", 11,
    color=GREY_TEXT)
box, tf = tb(12.00, 6.99, 0.75, 0.30)
pp = para(tf, first=True)
pp.alignment = PP_ALIGN.RIGHT
run(pp, "FIG. 01", 11, bold=True, color=TEAL)

# renumber (the slide count is unchanged, but keep numbers true)
for i, sl in enumerate(prs.slides, 1):
    for sh in sl.shapes:
        if sh.has_text_frame and sh.text_frame.text.strip().isdigit() \
                and sh.left > Inches(12) and sh.top > Inches(7):
            sh.text_frame.paragraphs[0].runs[0].text = str(i)

prs.save(OUT)
print("slides:", len(prs.slides))
print("wrote", OUT)
