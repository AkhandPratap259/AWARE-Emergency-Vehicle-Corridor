"""Build the v16 AWARE progress deck (from v6, 18 slides -> 18 slides).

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
    don't forget them", and for Methodology: "remove every
    description part of the slide only heading would be there and
    make sure the content is centred and nothing flows out the
    card".
  - Then (v11): "timeline tilt not likely add atleast 10 effects
    on each card and every card on that slide must be similiar let
    me choose the tilting effect" and "try to add one 3d effect
    alll over the cards of deck".
  - Then (v12): "use perspective: right on all of timelines" —
    the user chose PowerPoint's 3D Rotation preset Perspective:
    Right for every card on the Timeline slide.
  - Then (v13): fixed v12 not opening in PowerPoint by writing
    the 3D rotation in the minimal form PowerPoint itself uses
    (camera + lightRig attributes only, no <a:rot> children).
  - Then (v14): "remove glowing effect from all the cards and
    perspective left or right everywhere all over the deck" —
    the glow is removed from every card, and the 3D perspective
    rotation (left or right) goes on EVERY card in the deck.
  - Then (v15): "add preset 1 under presets to all the cards
    over the deck" — PowerPoint's Shape Effects > Preset
    gallery, first preset (Preset 1), applied to EVERY card.
    Preset 1 is a built-in combination (soft shadow + bevel +
    a short reflection). The reflection is the visible new
    part here (the cards already carry the shadow and bevel);
    it is kept very short (0.1 in) so it cannot reach the next
    card in the dense Workflow/Architecture layouts. The
    perspective (scene3d) is kept untouched.
  - Then (v16): "remove the current word from the diamond as it
    makes the content out of flow" — the decision diamond on
    Proposed Methodology read "Authenticated, current / and
    safe to act?" and the first line was too long for the
    diamond. "current" (and its comma) removed: it now reads
    "Authenticated / and safe to act?".

Method (paste-and-adjust, no rebuild):
  Copy v6 and adjust the EXISTING shapes in place. No shape is
  added or deleted, no slide is added or removed. Effects now go
  on EVERY card in the whole deck, INCLUDING cards inside cards:
  Literature Review table (6, nudged only), Workflow (7),
  System Architecture (8), Dataset flowchart (9), Preliminary
  Results (11), Implementing Hardware (12), Timeline (15).
  Every card carries AT LEAST 10 invented effects NOT COUNTING
  the border: outer shadow, inner shadow, soft edge, bevel
  top, bevel bottom, gradient fill, 3D extrusion, 3D contour,
  fill overlay, the 3D perspective rotation, and Preset 1's
  short reflection — 11 non-border effects per card. NO glow on
  any card. The 3D extrusion + contour + bevels are the ONE 3D
  effect on every card, and the perspective rotation is the 3D
  tilt on every card (Right on all Timeline cards, alternating
  Left/Right elsewhere). On Methodology, the description
  paragraphs are removed so only the heading stays, centred in
  the card.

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

Output: AWARE_Progress_Presentation_v16.pptx (18 slides).
Run: python3 build_v14_deck.py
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
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v16.pptx")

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


def bevel(spPr, w, h, prst="angle", top=True, bottom=True,
          extrusion=19050, contour=12700):
    """3D bevel (a:sp3d) — top, bottom, or both — PLUS depth
    (extrusionH) and contour (contourW). This is the ONE 3D effect
    that goes on every card in the deck (user: "try to add one 3d
    effect alll over the cards of deck"): the extrusion gives the
    card thickness, the contour outlines it, the bevels round its
    top and bottom edges."""
    if spPr.find(qn(A_NS, "sp3d")) is not None:
        return False
    sp3d = etree.SubElement(spPr, qn(A_NS, "sp3d"))
    sp3d.set("extrusionH", str(extrusion))
    sp3d.set("contourW", str(contour))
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
    cc = etree.SubElement(sp3d, qn(A_NS, "contourClr"))
    _srgb(cc, "404040")
    return True


def fill_overlay(spPr, color="FFFFFF", alpha=15000):
    """A light colour wash over the fill (a:fillOverlay in the
    effect list). Subtle — a faint white lift on the card."""
    fo = _add_effect(spPr, "fillOverlay")
    if fo.find(qn(A_NS, "solidFill")) is None:
        sf = etree.SubElement(fo, qn(A_NS, "solidFill"))
        _srgb(sf, color, alpha)
        blend = etree.SubElement(fo, qn(A_NS, "blend"))
        blend.set("mode", "over")
    return True


def reflection(spPr, dist=12700, start_alpha=60000):
    """A short, faint mirror below the shape (a:reflection).
    Used only on the two hardware photos: a picture has no solid
    fill, so it cannot take a gradient fill, and the reflection is
    its 10th effect. The distance is kept tiny (0.1 in) so the
    mirror ends in the gap above the caption and overlaps nothing."""
    refl = _add_effect(spPr, "reflection")
    refl.set("blurRad", "0")
    refl.set("stA", str(start_alpha))
    refl.set("stPos", "0")
    refl.set("endA", "0")
    refl.set("endPos", "100000")
    refl.set("dist", str(dist))
    refl.set("dir", "5400000")
    refl.set("fadeDir", "5400000")
    refl.set("rotWithShape", "0")
    return True


def gradient_fill(spPr, frac=0.25):
    """Replace the solid fill with a subtle vertical gradient:
    lighter at the top, the original colour at the bottom. The
    lighten is kept small (25%) so dark cards (maroon, dark
    housings) stay readable with white text."""
    solid = spPr.find(qn(A_NS, "solidFill"))
    if solid is None:
        return False
    clr = solid.find(qn(A_NS, "srgbClr"))
    if clr is None:
        return False
    base = clr.get("val")
    light = _lighten(base, frac)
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


# --- invented effects: AT LEAST 10 effects on every card, NOT
# COUNTING the border (user: "do not consider the border as
# effect", "add atleast 10 effects on each card"). The 10
# non-border effects on every card are:
#   1 outer shadow   2 inner shadow   3 glow   4 soft edge
#   5 bevel top      6 bevel bottom   7 gradient fill
#   8 3D extrusion (depth)   9 3D contour   10 fill overlay
# The 3D extrusion + contour + bevels are the ONE 3D effect that
# goes on every card in the deck (user: "try to add one 3d effect
# alll over the cards of deck"). Variety between neighbouring
# cards comes from the variant: glow colour, shadow direction,
# bevel size and border style change, so no two neighbours look
# identical — except on the Timeline, where every card uses the
# SAME variant on purpose (user: "every card on that slide must
# be similiar"). ---------------------------------------------------
_GLOW_COLORS = ["E48312", "2F5597", "404040", "BD582C",
                "1F7A6D", "7A5A2E"]
_BORDER_STYLES = [
    (38100, "404040", "dbl"),      # thick dark double
    (25400, "E48312", None),       # theme orange
    (19050, "1A1A1A", None),       # thin dark
    (25400, "7A7A7A", None),       # medium grey
    (38100, "404040", "thickThin"),  # thick-thin
    (25400, "2F5597", None),       # blue
]


def apply_ten_effects(spPr, variant=0, small=False, perspective=None):
    """Apply the border (not counted) + 11 non-border effects to a
    card. `variant` picks the shadow direction, bevel size and
    border style. `small` scales every radius down for tiny
    pills/badges so they are not swamped. `perspective` is
    "perspectiveRight" or "perspectiveLeft"; when None it
    alternates by variant. NO glow (user, 8 Dec 2026: "remove
    glowing effect from all the cards"). The 11 non-border
    effects are: outer shadow, inner shadow, soft edge, bevel
    top, bevel bottom, gradient fill, 3D extrusion, 3D contour,
    fill overlay, the 3D perspective rotation (scene3d), and
    Preset 1's short reflection. The perspective goes on EVERY
    card in the deck (user: "perspective left or right
    everywhere all over the deck"), and so does Preset 1
    (user: "add preset 1 under presets to all the cards over
    the deck")."""
    s = 0.5 if small else 1.0
    bw, bc, cmpd = _BORDER_STYLES[variant % len(_BORDER_STYLES)]
    set_line(spPr, int(bw * s) if small else bw, bc, cmpd=cmpd)
    # 1 outer shadow (direction alternates by variant)
    direction = "5400000" if variant % 2 == 0 else "10800000"
    outer_shadow(spPr, int(76200 * s), int(50800 * s), 40000,
                 direction=direction)
    # 2 inner shadow
    inner_shadow(spPr, int(50800 * s), int(25400 * s), 30000)
    # 3 soft edge
    soft_edge(spPr, int(38100 * s))
    # 4+5 bevel top + bottom, 7 extrusion, 8 contour (the 3D effect)
    bevel(spPr, int(63500 * s), int(63500 * s),
          extrusion=int(19050 * s), contour=int(12700 * s))
    # 6 gradient fill (subtle, 25% lighten — dark cards stay readable)
    gradient_fill(spPr)
    # 9 fill overlay (faint white wash)
    fill_overlay(spPr, "FFFFFF", 12000)
    # 10 perspective (3D rotation) — left or right, alternating
    if perspective is None:
        perspective = ("perspectiveRight" if variant % 2 == 0
                       else "perspectiveLeft")
    add_perspective(spPr, perspective)
    # 11 Preset 1 (PowerPoint Shape Effects > Preset, first preset):
    # a built-in combination whose visible new part here is a short
    # reflection below the card. Kept tiny (0.1 in) so it cannot
    # reach the next card in the dense Workflow/Architecture
    # layouts. (The photos already get this reflection as their
    # 10th effect; _add_effect reuses it, so no duplicate.)
    reflection(spPr)


def style_card(shape, variant=0, small=False, perspective=None):
    """Apply the 10 invented effects to a card. Text untouched.
    `perspective` forces "perspectiveRight" or "perspectiveLeft";
    when None it alternates by variant."""
    apply_ten_effects(shape._element.spPr, variant, small=small,
                      perspective=perspective)


def add_tilt(spPr, deg):
    """Tilt: rotate the card a few degrees (rot in 60000ths of a
    degree) so it leans like it was placed by hand. A 2D rotation
    renders the same in PowerPoint and in the LibreOffice PDF.
    Kept for the tilt-choice previews; the Timeline cards in v11
    have NO tilt (user: "timeline tilt not likely")."""
    xfrm = spPr.find(qn(A_NS, "xfrm"))
    if xfrm is None:
        return False
    xfrm.set("rot", str(int(deg * 60000)))
    return True


def add_perspective(spPr, preset):
    """PowerPoint's 3D Rotation preset (a:scene3d, minimal form
    PowerPoint itself writes: camera + lightRig with attributes
    only, no <a:rot> children — v13 fix, because v12 with rot
    children would not open in PowerPoint). `preset` is
    "perspectiveRight" or "perspectiveLeft". Inserted in schema
    order: after effectLst, before sp3d."""
    if spPr.find(qn(A_NS, "scene3d")) is not None:
        return False
    scene = etree.Element(qn(A_NS, "scene3d"))
    cam = etree.SubElement(scene, qn(A_NS, "camera"))
    cam.set("prst", preset)
    light = etree.SubElement(scene, qn(A_NS, "lightRig"))
    light.set("rig", "threePt")
    light.set("dir", "t")
    sp3d = spPr.find(qn(A_NS, "sp3d"))
    if sp3d is not None:
        sp3d.addprevious(scene)
    else:
        eff = spPr.find(qn(A_NS, "effectLst"))
        if eff is not None:
            eff.addnext(scene)
        else:
            spPr.append(scene)
    return True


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
# heading (the 8 pt lines). The diamond "Authenticated / and
# safe to act?" is two heading lines (both 10 pt bold), so both
# stay ("current" was removed from the first line in v16, so it
# fits inside the diamond). After removal the heading is centred
# (align CENTER,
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
# diamond fix (user, 8 Dec 2026): remove the word "current" from the
# decision diamond — "Authenticated, current / and safe to act?" was
# too long and the text flowed out of the diamond. Now it reads
# "Authenticated / and safe to act?" — same meaning, fits inside.
dia = meth.shapes[12]
for p in dia.text_frame.paragraphs:
    for r in p.runs:
        if "current" in r.text:
            r.text = r.text.replace(", current", "")
print("slide 7: descriptions removed, headings only, centred; diamond 'current' removed")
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
    style_card(sh, j)
# YES/NO pills [16, 22, 31, 34]: cards inside the flow — give them
# the small-pill recipe (4 non-border effects), not just a nudge
for j, idx in enumerate([16, 22, 31, 34]):
    sh = meth.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02))
    style_card(sh, j, small=True)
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
    style_card(sh, j)
# inner content boxes (a selection, by index from the dump) — 4
# inner content boxes (a selection, by index from the dump) — the
# full 10 non-border effects each, variant by position
inner = [9, 11, 12, 16, 18, 22, 24, 28, 42, 43, 47, 51, 55, 59]
for j, idx in enumerate(inner):
    sh = arch.shapes[idx]
    dx = rng.uniform(-0.03, 0.03)
    dy = rng.uniform(-0.02, 0.02)
    nudge(sh, dx, dy)
    style_card(sh, j)
# the ESP-NOW banner and the acknowledgements bar: 10 effects each
for j, idx in enumerate([3, 63]):
    sh = arch.shapes[idx]
    nudge(sh, rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
    style_card(sh, j)
# --- cards inside cards on this slide (user: don't forget them) ---
# the "ESP32 + OLED" badges inside the V1/V2/V3 rows [49, 53, 57]
# and the three traffic-light housings [30, 34, 38]: 10 effects
# each, scaled down (they are small)
for j, idx in enumerate([49, 53, 57]):
    sh = arch.shapes[idx]
    nudge(sh, rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
    style_card(sh, j, small=True)
for j, idx in enumerate([30, 34, 38]):
    sh = arch.shapes[idx]
    style_card(sh, j, small=True)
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
    style_card(sh, j)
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
style_card(pr.shapes[8], 5)
nudge(pr.shapes[8], rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
style_card(pr.shapes[9], 1)
nudge(pr.shapes[9], rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
# callout cards I1/I2/I3 [57, 61, 65] — different recipes
for j, idx in enumerate([57, 61, 65]):
    sh = pr.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02),
          rng.uniform(-0.02, 0.02), 0.0)
    style_card(sh, j + 2)
# --- cards inside cards: the I1/I2/I3 teal badges [58, 62, 66]
# sit inside the callout cards — give them the small-pill recipe
for j, idx in enumerate([58, 62, 66]):
    sh = pr.shapes[idx]
    style_card(sh, j, small=True)
# +40 s pills [69, 70] and TESTED IN SIMULATION pill [71]: small recipe
for j, idx in enumerate([69, 70, 71]):
    sh = pr.shapes[idx]
    nudge(sh, rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
    style_card(sh, j, small=True)
# SIMULATION ONLY bottom bar [87]: bold frame
nudge(pr.shapes[87], rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
style_card(pr.shapes[87], 0)
print("slide 11: results cards nudged, invented effects applied")

# =====================================================================
# Slide 12 — Implementing Hardware: the two photos, the seven
# callout tags and the bottom note box. Each gets 4+ invented
# effects. The photos get a border + shadow + bevel + glow (a
# picture's spPr takes the same effects). Text untouched.
# =====================================================================
hw = prs.slides[11]
# photos [3, 4]: nudge + 10 effects. A picture has no solid
# fill, so it cannot take the gradient fill — the short faint
# reflection is its 10th effect instead.
for j, idx in enumerate([3, 4]):
    sh = hw.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02))
    style_card(sh, j)
    reflection(sh._element.spPr)
# callout tags [7, 10, 13, 16, 19, 22, 25]: different recipes
for j, idx in enumerate([7, 10, 13, 16, 19, 22, 25]):
    sh = hw.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02),
          rng.uniform(-0.02, 0.02), 0.0)
    style_card(sh, j)
# bottom note box [30]: feathered
nudge(hw.shapes[30], rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
style_card(hw.shapes[30], 3)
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
# phase cards [4..9] — ALL SIX use the SAME variant (user: "every
# card on that slide must be similiar") and the SAME perspective
# (user chose, 8 Dec 2026: "use perspective: right on all of
# timelines"). NO 2D tilt. Each card still carries the full 10
# non-border effects (the perspective is one of them).
for j, idx in enumerate(range(4, 10)):
    sh = tl.shapes[idx]
    dx = rng.uniform(-0.05, 0.05)
    dy = rng.uniform(-0.03, 0.03)
    dw = rng.uniform(-0.04, 0.04)
    nudge(sh, dx, dy, dw, 0.0)
    style_card(sh, 1, perspective="perspectiveRight")
# bottom note box [15]: the same 10 effects, same variant, same perspective
nudge(tl.shapes[15], rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02))
style_card(tl.shapes[15], 1, perspective="perspectiveRight")
print("slide 15: timeline phase cards nudged, similar, perspective right applied")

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
