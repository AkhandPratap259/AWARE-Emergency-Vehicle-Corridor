"""Build the v10 AWARE progress deck (from v6, 18 slides -> 18 slides).

User instructions, 8 Dec 2026:
  - The v6 PDF "is not bad", but "its cards are likely to be
    designed by ai — just improve them".
  - "just paste the content and adjust it accordingly" — keep the
    content exactly as it is; do NOT retype it letter by letter
    and do NOT build anything from scratch.
  - "flowcharts are to be drawn not only be written by text" and
    "don't forget add properties that powerpoint provides mean 3d,
    shadow and many more that are available for the cards".
  - "make sure ppt and pdf looks same this time".
  - The user shared an example of card effects and said: "you
    dont have to copy the same but you can go similar of that" —
    and then: "don't just copy the effect invent as much as you
    can for the effects".
  - Then: "add these types of effect everywhere u find the cards
    all over the ppt" and "these are very few effects mount least
    4 effect on each card".
  - Then (v10): "in timeline cards adds some tilting effect
    also", "do not consider the border as effect try others",
    "if there are cards inside a card anywhere all over the deck
    don't forget them make some impressions on that also", and
    for Methodology: "remove every description part of the slide
    only heading would be there and make sure the content is
    centred and nothing flows out the card".

Method (paste-and-adjust, no rebuild):
  Copy v6 and adjust the EXISTING shapes in place. No shape is
  added or deleted, no slide is added or removed. Effects now go
  on EVERY card in the whole deck, INCLUDING cards inside cards:
  Literature Review table (6, nudged only), Workflow (7),
  System Architecture (8), Dataset flowchart (9), Preliminary
  Results (11), Implementing Hardware (12), Timeline (15).
  Every card carries AT LEAST 4 invented effects NOT COUNTING
  the border. The Timeline phase cards also get a 3D tilt.
  On Methodology, the description paragraphs are removed so
  only the heading stays, centred in the card.

  What "improve the cards" means here:
  1. Hand-made placement: the cards were on a machine-perfect
     grid (identical widths, identical gaps, perfectly centred).
     Each card is nudged a few hundredths of an inch off that
     grid and its width/height varied a touch, so the layout
     reads as placed by hand, not by a machine. Nudges are
     small (0.01–0.05 in) and seeded, so nothing overlaps and
     nothing leaves the slide.
  2. INVENTED effect variety (not one copied look): each card
     gets a different combination of PowerPoint's own effects —
     thick dark double border, warm glow, deep drop shadow,
     feathered soft edges, inner shadow, gradient fill, cool
     glow, thick-thin border — using the native OOXML elements
     (a:ln / a:effectLst / a:sp3d / a:gradFill) that PowerPoint
     itself writes. No two neighbouring cards look identical,
     which is the opposite of the machine-perfect AI look.
     These are explicit in the file, so LibreOffice (the PDF
     renderer) and PowerPoint show the same visual.
  3. The LR table is nudged off-centre and its row heights are
     varied a touch, so it reads as laid out by hand.

PPTX == PDF check: after building, render with LibreOffice
headless and inspect the changed slides; the render must show
the same effects, positions and text as the PPTX.

Output: AWARE_Progress_Presentation_v10.pptx (18 slides).
Run: python3 build_v10_deck.py
"""
import copy
import os
import random
import shutil

from pptx import Presentation
from pptx.util import Emu, Inches
from lxml import etree

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "AWARE_Progress_Presentation_v6.pptx")
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v10.pptx")

A_NS = "http://schemas.openxmlformats.org/drawingml/2006/main"
P_NS = "http://schemas.openxmlformats.org/presentationml/2006/main"


def qn(ns, tag):
    return "{%s}%s" % (ns, tag)


# ---------------------------------------------------------------------
# INVENTED effect variety — PowerPoint's own effects, combined
# differently on each card (not one copied look). All are explicit
# OOXML (a:ln / a:effectLst / a:sp3d / a:gradFill) that PowerPoint
# itself writes, so LibreOffice and PowerPoint render the same.
# ---------------------------------------------------------------------

# Effect-list child order in DrawingML (CT_EffectList).
_EFFECT_ORDER = ["blur", "fillOverlay", "glow", "innerShdw",
                 "outerShdw", "reflection", "softEdge"]


def _effect_list(spPr):
    """Return the shape's <a:effectLst>, creating it in the right
    place (after <a:ln>) if missing. python-pptx already writes an
    empty one into many shapes, so reuse it."""
    eff = spPr.find(qn(A_NS, "effectLst"))
    if eff is None:
        eff = etree.Element(qn(A_NS, "effectLst"))
        ln = spPr.find(qn(A_NS, "ln"))
        if ln is not None:
            ln.addnext(eff)
        else:
            spPr.insert(0, eff)
    return eff


def _add_effect(spPr, tag):
    """Create (or reuse) one effect child of <a:effectLst>,
    inserted in DrawingML schema order. Returns the element."""
    eff = _effect_list(spPr)
    el = eff.find(qn(A_NS, tag))
    if el is not None:
        return el
    el = etree.Element(qn(A_NS, tag))
    pos = _EFFECT_ORDER.index(tag)
    inserted = False
    for child in eff:
        name = child.tag.split("}")[-1]
        if name in _EFFECT_ORDER and _EFFECT_ORDER.index(name) > pos:
            child.addprevious(el)
            inserted = True
            break
    if not inserted:
        eff.append(el)
    return el


def _srgb(parent, hexval, alpha=None):
    clr = etree.SubElement(parent, qn(A_NS, "srgbClr"))
    clr.set("val", hexval)
    if alpha is not None:
        a = etree.SubElement(clr, qn(A_NS, "alpha"))
        a.set("val", str(alpha))
    return clr


def _lighten(hexval, frac=0.45):
    r = int(hexval[0:2], 16)
    g = int(hexval[2:4], 16)
    b = int(hexval[4:6], 16)
    r = int(r + (255 - r) * frac)
    g = int(g + (255 - g) * frac)
    b = int(b + (255 - b) * frac)
    return "%02X%02X%02X" % (r, g, b)


def set_line(spPr, width_emu, colour, cmpd=None):
    """Set the card outline: width, colour, optional compound
    type (dbl = double line, thickThin, ...)."""
    ln = spPr.find(qn(A_NS, "ln"))
    if ln is None:
        ln = etree.Element(qn(A_NS, "ln"))
        fill = None
        for child in spPr:
            if child.tag in (qn(A_NS, "noFill"), qn(A_NS, "solidFill"),
                             qn(A_NS, "gradFill"), qn(A_NS, "blipFill"),
                             qn(A_NS, "pattFill"), qn(A_NS, "grpFill")):
                fill = child
                break
        if fill is not None:
            fill.addnext(ln)
        else:
            spPr.insert(0, ln)
    ln.set("w", str(width_emu))
    if cmpd:
        ln.set("cmpd", cmpd)
    solid = ln.find(qn(A_NS, "solidFill"))
    if solid is None:
        solid = etree.SubElement(ln, qn(A_NS, "solidFill"))
    clr = solid.find(qn(A_NS, "srgbClr"))
    if clr is None:
        clr = etree.SubElement(solid, qn(A_NS, "srgbClr"))
    clr.set("val", colour)
    return True


def outer_shadow(spPr, blur, dist, alpha, direction="5400000"):
    """Soft drop shadow (outerShdw). blur/dist in EMU, alpha 0-100000."""
    shdw = _add_effect(spPr, "outerShdw")
    shdw.set("blurRad", str(blur))
    shdw.set("dist", str(dist))
    shdw.set("dir", direction)
    shdw.set("rotWithShape", "0")
    for old in shdw.findall(qn(A_NS, "srgbClr")):
        shdw.remove(old)
    _srgb(shdw, "000000", alpha)
    return True


def inner_shadow(spPr, blur, dist, alpha, direction="5400000"):
    """Inner shadow (innerShdw) — depth inside the card edge."""
    shdw = _add_effect(spPr, "innerShdw")
    shdw.set("blurRad", str(blur))
    shdw.set("dist", str(dist))
    shdw.set("dir", direction)
    for old in shdw.findall(qn(A_NS, "srgbClr")):
        shdw.remove(old)
    _srgb(shdw, "000000", alpha)
    return True


def glow(spPr, rad, colour, alpha):
    """Coloured glow around the card (a:glow)."""
    g = _add_effect(spPr, "glow")
    g.set("rad", str(rad))
    for old in g.findall(qn(A_NS, "srgbClr")):
        g.remove(old)
    _srgb(g, colour, alpha)
    return True


def soft_edge(spPr, rad):
    """Feathered soft edges (a:softEdge)."""
    se = _add_effect(spPr, "softEdge")
    se.set("rad", str(rad))
    return True


def bevel(spPr, w, h, prst="angle", top=True, bottom=True):
    """3D bevel (a:sp3d) — top, bottom, or both."""
    if spPr.find(qn(A_NS, "sp3d")) is not None:
        return False
    sp3d = etree.SubElement(spPr, qn(A_NS, "sp3d"))
    if top:
        bevT = etree.SubElement(sp3d, qn(A_NS, "bevelT"))
        bevT.set("w", str(w))
        bevT.set("h", str(h))
        bevT.set("prst", prst)
    if bottom:
        bevB = etree.SubElement(sp3d, qn(A_NS, "bevelB"))
        bevB.set("w", str(w))
        bevB.set("h", str(h))
        bevB.set("prst", prst)
    return True


def gradient_fill(spPr):
    """Replace the solid fill with a subtle vertical gradient:
    lighter at the top, the original colour at the bottom."""
    solid = spPr.find(qn(A_NS, "solidFill"))
    if solid is None:
        return False
    clr = solid.find(qn(A_NS, "srgbClr"))
    if clr is None:
        return False
    base = clr.get("val")
    light = _lighten(base, 0.45)
    grad = etree.Element(qn(A_NS, "gradFill"))
    lst = etree.SubElement(grad, qn(A_NS, "gsLst"))
    for pos, val in ((0, light), (100000, base)):
        gs = etree.SubElement(lst, qn(A_NS, "gs"))
        gs.set("pos", str(pos))
        _srgb(gs, val)
    lin = etree.SubElement(grad, qn(A_NS, "lin"))
    lin.set("ang", "5400000")  # 90 deg = top to bottom
    lin.set("scaled", "1")
    solid.addprevious(grad)
    spPr.remove(solid)
    return True


# --- invented recipes: a different combination per card, and
# AT LEAST 4 effects on every card NOT COUNTING the border
# (user: "do not consider the border as effect try others").
# Count only: outer shadow, inner shadow, glow, soft edge,
# bevel, gradient fill, tilt. Every recipe has 4+ of those. ---
def recipe_bold_frame(spPr):
    """Double border + soft drop shadow + bevel T+B + glow + inner shadow."""
    set_line(spPr, 38100, "404040", cmpd="dbl")
    outer_shadow(spPr, 76200, 50800, 40000)
    bevel(spPr, 95250, 95250)
    glow(spPr, 50800, "404040", 40000)
    inner_shadow(spPr, 50800, 25400, 30000)


def recipe_warm_glow(spPr):
    """Orange border + orange glow + soft shadow + bevel T + soft edge."""
    set_line(spPr, 25400, "E48312")
    glow(spPr, 63500, "E48312", 60000)
    outer_shadow(spPr, 63500, 38100, 30000)
    bevel(spPr, 63500, 63500, bottom=False)
    soft_edge(spPr, 38100)


def recipe_deep_drop(spPr):
    """Thin border + deep shadow + bevel T+B + inner shadow + glow."""
    set_line(spPr, 19050, "1A1A1A")
    outer_shadow(spPr, 63500, 76200, 50000)
    bevel(spPr, 63500, 63500)
    inner_shadow(spPr, 50800, 25400, 35000)
    glow(spPr, 50800, "1A1A1A", 35000)


def recipe_feathered(spPr):
    """Feathered edges + soft shadow + border + bevel T + inner shadow."""
    set_line(spPr, 25400, "7A7A7A")
    soft_edge(spPr, 63500)
    outer_shadow(spPr, 76200, 38100, 35000)
    bevel(spPr, 63500, 63500, bottom=False)
    inner_shadow(spPr, 50800, 25400, 30000)


def recipe_inner_depth(spPr):
    """Inner shadow + bevel T+B + border + outer shadow + glow."""
    set_line(spPr, 25400, "404040")
    inner_shadow(spPr, 63500, 38100, 40000)
    bevel(spPr, 95250, 95250)
    outer_shadow(spPr, 63500, 38100, 30000)
    glow(spPr, 50800, "404040", 35000)


def recipe_gradient_lift(spPr):
    """Gradient fill + border + shadow + bevel T + soft edge."""
    set_line(spPr, 25400, "404040")
    gradient_fill(spPr)
    outer_shadow(spPr, 76200, 50800, 35000)
    bevel(spPr, 63500, 63500, bottom=False)
    soft_edge(spPr, 38100)


def recipe_cool_glow(spPr):
    """Cool blue glow + shadow + bevel T+B + inner shadow."""
    set_line(spPr, 25400, "2F5597")
    glow(spPr, 76200, "2F5597", 50000)
    outer_shadow(spPr, 63500, 38100, 30000)
    bevel(spPr, 63500, 63500)
    inner_shadow(spPr, 50800, 25400, 35000)


def recipe_thick_thin(spPr):
    """Thick-thin border + shadow + bevel T + glow + soft edge."""
    set_line(spPr, 38100, "404040", cmpd="thickThin")
    outer_shadow(spPr, 76200, 50800, 40000)
    bevel(spPr, 63500, 63500, bottom=False)
    glow(spPr, 50800, "404040", 40000)
    soft_edge(spPr, 38100)


RECIPES = [recipe_bold_frame, recipe_warm_glow, recipe_deep_drop,
           recipe_feathered, recipe_inner_depth, recipe_gradient_lift,
           recipe_cool_glow, recipe_thick_thin]


def recipe_small_pill(spPr):
    """For tiny pills: thin border + soft shadow + bevel T + soft
    edge + glow — 4 non-border effects, all subtle so the small
    pill is not swamped."""
    set_line(spPr, 12700, "404040")
    outer_shadow(spPr, 38100, 25400, 30000)
    bevel(spPr, 38100, 38100, bottom=False)
    soft_edge(spPr, 25400)
    glow(spPr, 25400, "404040", 30000)


def add_tilt(spPr, deg):
    """Tilt: rotate the card a few degrees (rot in 60000ths of a
    degree) so it leans like it was placed by hand. A 2D rotation
    renders the same in PowerPoint and in the LibreOffice PDF,
    unlike the 3D scene rotation which LibreOffice barely shows.
    Positive deg leans the card clockwise, negative leans it
    counter-clockwise. Alternate the sign per card."""
    xfrm = spPr.find(qn(A_NS, "xfrm"))
    if xfrm is None:
        return False
    xfrm.set("rot", str(int(deg * 60000)))
    return True


def style_card(shape, recipe):
    """Apply one invented recipe to a card. Text and content untouched."""
    recipe(shape._element.spPr)


def nudge(shape, dx_in, dy_in, dw_in=0.0, dh_in=0.0):
    """Move/resize a shape by inches (keeps text untouched)."""
    shape.left = Emu(int(shape.left) + int(dx_in * 914400))
    shape.top = Emu(int(shape.top) + int(dy_in * 914400))
    if dw_in:
        shape.width = Emu(int(shape.width) + int(dw_in * 914400))
    if dh_in:
        shape.height = Emu(int(shape.height) + int(dh_in * 914400))


def shape_text(shape):
    if shape.has_text_frame:
        return shape.text_frame.text
    return ""


shutil.copy(SRC, OUT)
prs = Presentation(OUT)
rng = random.Random(20261208)  # seeded: same result every run

# =====================================================================
# Slide 6 — Literature Review table: nudge off-centre, vary rows.
# (The table is a GraphicFrame; its position and row heights are
# adjusted, its text is untouched.)
# =====================================================================
lr = prs.slides[5]
tbl_shape = None
for sh in lr.shapes:
    if sh.has_table:
        tbl_shape = sh
assert tbl_shape is not None, "slide 6 has no table"
# nudge the whole table slightly right and down, off the perfect centre
tbl_shape.left = Emu(int(tbl_shape.left) + int(0.04 * 914400))
tbl_shape.top = Emu(int(tbl_shape.top) + int(0.03 * 914400))
tbl = tbl_shape.table
# vary row heights a touch (header a little taller, one row shorter)
for i, row in enumerate(tbl.rows):
    if i == 0:
        row.height = Emu(int(row.height) + int(0.06 * 914400))
    elif i == 3:
        row.height = Emu(int(row.height) - int(0.04 * 914400))
    else:
        row.height = Emu(int(row.height) + int(rng.choice([-0.02, 0.0, 0.02]) * 914400))
print("slide 6: table nudged, row heights varied")

# =====================================================================
# Slide 7 — Proposed Methodology workflow: the flowchart boxes.
# Nudge each box off the perfect centre column, vary widths a
# touch, add shadow + bevel to the main step/diamond cards.
# Connector lines are left exactly where they are.
# =====================================================================
meth = prs.slides[6]
# --- Methodology content change (user, 8 Dec 2026): remove every
# description part — only the heading stays in each card. A
# paragraph is a description when it is NOT the 10 pt bold
# heading (the 8 pt lines). The diamond "Authenticated, current
# / and safe to act?" is two heading lines (both 10 pt bold), so
# both stay. After removal the heading is centred (align CENTER,
# anchor MIDDLE were already set) and word_wrap keeps it inside
# the card — nothing flows out. -----------------------------------
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
meth_cards = [5, 6, 8, 10, 12, 17, 19, 23, 25, 29, 32, 35]
for idx in meth_cards:
    sh = meth.shapes[idx]
    tf = sh.text_frame
    for p in list(tf.paragraphs):
        is_heading = False
        for r in p.runs:
            if r.font.size is not None and r.font.size.pt == 10.0 \
                    and r.font.bold:
                is_heading = True
        if not is_heading:
            p._p.getparent().remove(p._p)
    # re-centre what is left (it already was, but make it explicit)
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    for p in tf.paragraphs:
        p.alignment = PP_ALIGN.CENTER
    tf.word_wrap = True
print("slide 7: descriptions removed, headings only, centred")
# main workflow boxes: the 4 numbered steps (idx 5,6,8,10), the two
# decision diamonds (12, 29) and the outcome boxes (17,19,23,25,32,35)
# Each card gets a DIFFERENT invented recipe, round-robin, so no two
# neighbouring cards look the same. Each recipe has 4+ non-border
# effects (border does not count).
for j, idx in enumerate(meth_cards):
    sh = meth.shapes[idx]
    dx = rng.uniform(-0.04, 0.04)
    dy = rng.uniform(-0.02, 0.03)
    dw = rng.uniform(-0.03, 0.03)
    nudge(sh, dx, dy, dw, 0.0)
    style_card(sh, RECIPES[j % len(RECIPES)])
# YES/NO pills [16, 22, 31, 34]: cards inside the flow — give them
# the small-pill recipe (4 non-border effects), not just a nudge
for idx in [16, 22, 31, 34]:
    sh = meth.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02))
    style_card(sh, recipe_small_pill)
print("slide 7: workflow cards nudged, invented effects applied")

# =====================================================================
# Slide 8 — System Architecture: the five column cards and their
# inner boxes. Nudge each column off the perfect grid, vary widths
# a touch, add shadow + bevel to the column cards and inner boxes.
# The traffic-light dots and the banner/ack bars are left alone.
# =====================================================================
arch = prs.slides[7]
# the five white column cards (idx 6, 13, 19, 25, 44) — each gets a
# different invented recipe, so the five columns do not look identical
arch_cards = [6, 13, 19, 25, 44]
for j, idx in enumerate(arch_cards):
    sh = arch.shapes[idx]
    dx = rng.uniform(-0.05, 0.05)
    dy = rng.uniform(-0.02, 0.02)
    dw = rng.uniform(-0.04, 0.04)
    nudge(sh, dx, dy, dw, 0.0)
    style_card(sh, RECIPES[j % len(RECIPES)])
# inner content boxes (a selection, by index from the dump) — 4
# non-border effects each: soft shadow + bevel + glow + inner shadow
inner = [9, 11, 12, 16, 18, 22, 24, 28, 42, 43, 47, 51, 55, 59]
for idx in inner:
    sh = arch.shapes[idx]
    dx = rng.uniform(-0.03, 0.03)
    dy = rng.uniform(-0.02, 0.02)
    nudge(sh, dx, dy)
    spPr = sh._element.spPr
    set_line(spPr, 19050, "7A7A7A")
    outer_shadow(spPr, 63500, 38100, 30000)
    bevel(spPr, 38100, 38100, bottom=False)
    glow(spPr, 38100, "7A7A7A", 30000)
    inner_shadow(spPr, 38100, 25400, 30000)
# the ESP-NOW banner and the acknowledgements bar: 4 non-border effects
for idx in [3, 63]:
    sh = arch.shapes[idx]
    nudge(sh, rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
    spPr = sh._element.spPr
    set_line(spPr, 19050, "7A7A7A")
    outer_shadow(spPr, 63500, 38100, 30000)
    bevel(spPr, 38100, 38100, bottom=False)
    glow(spPr, 38100, "7A7A7A", 30000)
    inner_shadow(spPr, 38100, 25400, 30000)
# --- cards inside cards on this slide (user: don't forget them) ---
# the "ESP32 + OLED" badges inside the V1/V2/V3 rows [49, 53, 57]
# and the three traffic-light housings [30, 34, 38]: 4 non-border
# effects each, all subtle (they are small)
for idx in [49, 53, 57]:
    sh = arch.shapes[idx]
    nudge(sh, rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
    spPr = sh._element.spPr
    set_line(spPr, 12700, "2F3E4E")
    outer_shadow(spPr, 38100, 25400, 30000)
    bevel(spPr, 38100, 38100, bottom=False)
    soft_edge(spPr, 25400)
    glow(spPr, 25400, "2F3E4E", 30000)
for idx in [30, 34, 38]:
    sh = arch.shapes[idx]
    spPr = sh._element.spPr
    outer_shadow(spPr, 38100, 25400, 30000)
    bevel(spPr, 38100, 38100, bottom=False)
    soft_edge(spPr, 25400)
    inner_shadow(spPr, 38100, 25400, 30000)
print("slide 8: architecture columns nudged, invented effects applied")

# =====================================================================
# Slide 9 — Dataset / Experimental Setup: the 4 flowchart cards.
# Each gets a different invented recipe (4+ effects each).
# Connector lines are left exactly where they are.
# =====================================================================
ds = prs.slides[8]
ds_cards = [4, 5, 10, 12]
for j, idx in enumerate(ds_cards):
    sh = ds.shapes[idx]
    dx = rng.uniform(-0.04, 0.04)
    dy = rng.uniform(-0.02, 0.02)
    dw = rng.uniform(-0.03, 0.03)
    nudge(sh, dx, dy, dw, 0.0)
    style_card(sh, RECIPES[j % len(RECIPES)])
print("slide 9: dataset flowchart cards nudged, invented effects applied")

# =====================================================================
# Slide 11 — Preliminary Results: the two big cards, the I1/I2/I3
# callout cards, the +40 s pills, the TESTED IN SIMULATION pill and
# the SIMULATION ONLY bottom bar. Each gets 4+ invented effects.
# The chart lines, axes, markers and text are untouched. The
# maroon card keeps its maroon fill (no gradient lift on it, so
# the white text stays readable).
# =====================================================================
pr = prs.slides[10]
# big cards: chart card [8] and maroon card [9] — different recipes
style_card(pr.shapes[8], recipe_gradient_lift)
nudge(pr.shapes[8], rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
style_card(pr.shapes[9], recipe_warm_glow)
nudge(pr.shapes[9], rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
# callout cards I1/I2/I3 [57, 61, 65] — different recipes
for j, idx in enumerate([57, 61, 65]):
    sh = pr.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02),
          rng.uniform(-0.02, 0.02), 0.0)
    style_card(sh, RECIPES[(j + 2) % len(RECIPES)])
# --- cards inside cards: the I1/I2/I3 teal badges [58, 62, 66]
# sit inside the callout cards — give them the small-pill recipe
for idx in [58, 62, 66]:
    sh = pr.shapes[idx]
    style_card(sh, recipe_small_pill)
# +40 s pills [69, 70] and TESTED IN SIMULATION pill [71]: small recipe
for idx in [69, 70, 71]:
    sh = pr.shapes[idx]
    nudge(sh, rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
    style_card(sh, recipe_small_pill)
# SIMULATION ONLY bottom bar [87]: bold frame
nudge(pr.shapes[87], rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
style_card(pr.shapes[87], recipe_bold_frame)
print("slide 11: results cards nudged, invented effects applied")

# =====================================================================
# Slide 12 — Implementing Hardware: the two photos, the seven
# callout tags and the bottom note box. Each gets 4+ invented
# effects. The photos get a border + shadow + bevel + glow (a
# picture's spPr takes the same effects). Text untouched.
# =====================================================================
hw = prs.slides[11]
# photos [3, 4]: nudge + full recipe (border + shadow + bevel + glow)
for j, idx in enumerate([3, 4]):
    sh = hw.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02))
    style_card(sh, RECIPES[j % len(RECIPES)])
# callout tags [7, 10, 13, 16, 19, 22, 25]: different recipes
for j, idx in enumerate([7, 10, 13, 16, 19, 22, 25]):
    sh = hw.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02),
          rng.uniform(-0.02, 0.02), 0.0)
    style_card(sh, RECIPES[j % len(RECIPES)])
# bottom note box [30]: feathered
nudge(hw.shapes[30], rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
style_card(hw.shapes[30], recipe_feathered)
print("slide 12: hardware photos/tags nudged, invented effects applied")

# =====================================================================
# Slide 15 — Timeline: the six phase cards in a snake. They are
# identical boxes on a perfect grid (same size, even gaps). Nudge
# each card off the grid, vary widths a touch, add shadow + bevel.
# The orange connector arrows are left where they are (they join
# the cards), and the bottom note box gets a nudge + shadow.
# Text untouched.
# =====================================================================
tl = prs.slides[14]
# phase cards [4..9] — six different invented recipes, one per phase,
# so the snake does not look like six copies of one card. PLUS a
# tilt (user: "in timeline cards adds some tilting effect also"):
# alternate the lean per card so they sit like they were placed
# by hand. Tilt is a 5th non-border effect on these cards.
tilts = [1.5, -1.5, 1.0, -1.0, 1.5, -1.5]
for j, idx in enumerate(range(4, 10)):
    sh = tl.shapes[idx]
    dx = rng.uniform(-0.05, 0.05)
    dy = rng.uniform(-0.03, 0.03)
    dw = rng.uniform(-0.04, 0.04)
    nudge(sh, dx, dy, dw, 0.0)
    style_card(sh, RECIPES[j % len(RECIPES)])
    add_tilt(sh._element.spPr, tilts[j])
# bottom note box [15]: feathered + shadow + border + bevel + glow
nudge(tl.shapes[15], rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02))
_sp = tl.shapes[15]._element.spPr
set_line(_sp, 19050, "7A7A7A")
soft_edge(_sp, 63500)
outer_shadow(_sp, 63500, 38100, 30000)
bevel(_sp, 38100, 38100, bottom=False)
glow(_sp, 38100, "7A7A7A", 30000)
print("slide 15: timeline phase cards nudged, tilted, invented effects applied")

prs.save(OUT)

# ---------------------------------------------------------------------
# Deduplicate the zip. python-pptx can write a slide part twice
# when a presentation opened from a copy is saved (v7 showed a
# duplicate ppt/slides/slide7.xml). A duplicate part is invalid:
# PowerPoint and LibreOffice may read different copies, which
# would break the PPTX == PDF requirement. Rewrite the zip keeping
# only the LAST occurrence of each name (the most recent write).
# ---------------------------------------------------------------------
import tempfile
import zipfile

tmp = tempfile.mktemp(suffix=".pptx", dir=HERE)
seen = {}
with zipfile.ZipFile(OUT, "r") as zin:
    infos = zin.infolist()
    # keep the last index for each name
    last = {}
    for i, info in enumerate(infos):
        last[info.filename] = i
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED) as zout:
        for i, info in enumerate(infos):
            if last[info.filename] != i:
                continue
            zout.writestr(info, zin.read(info))
os.replace(tmp, OUT)
with zipfile.ZipFile(OUT, "r") as z:
    dups = [n for n, c in __import__("collections").Counter(z.namelist()).items() if c > 1]
print("duplicate entries after dedup:", dups)

print("slides:", len(prs.slides))
print("wrote", OUT)
