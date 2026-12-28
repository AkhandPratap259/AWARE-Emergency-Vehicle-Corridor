"""Build the v17 AWARE progress deck (from v6, 18 slides -> 18 slides).

v17 restyles EVERY card to match the reference flowchart the user
shared (8 Dec 2026): flat rounded cards, thin dark border, solid
pastel fill (light blue / light green), bold leading term + regular
text, no shadow, no glow, no bevel, no gradient, no 3D, no
perspective, no reflection. This REPLACES the v8-v16 invented
effects (10-11 effects per card, perspective, Preset 1) — the
user's latest instruction ("make all the cards look like these
exactly") overrides the earlier effects direction. The cards are
left on the v6 grid (no nudge) so they sit neatly aligned, like
the reference. Text is unchanged except the two content fixes
carried forward: Methodology descriptions removed (headings only)
and the diamond "current" removed.

Fill colours (sampled from the reference image):
  - light blue  #D6E4F0  (first two cards on each slide)
  - light green #D9EAD3  (the rest on each slide)
This mirrors the reference: its first two cards are blue, the
rest are green. Border: 1 pt solid dark grey #404040.

Also (user, 8 Dec 2026): the 2020 publisher is now known — Wu et
al. 2020 is in Transportation Research Part B: Methodological
(Elsevier), vol 141, pp 223-239, DOI 10.1016/j.trb.2020.09.011 —
so the LR table [1] cell goes from "2020" to
"2020 (Transportation Research Part B, Elsevier)". The deck's
author list for [1] (H. Wu, Y. Zhang, X. Liu) still does NOT
match the real paper (Jiaming Wu, Balazs Kulcsar, Soyoung Ahn,
Xiaobo Qu); the authors were NOT changed — flag to the guide.

Built from v6 (AWARE_Progress_Presentation_v6.pptx) by
build_v17_deck.py. No shapes added or deleted; no text changed
except the Methodology headings-only fix, the diamond "current"
removal, and the LR [1] publisher cell.
"""
import os, random
from lxml import etree
from pptx import Presentation
from pptx.util import Pt

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "AWARE_Progress_Presentation_v6.pptx")
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v17.pptx")
A_NS = "http://schemas.openxmlformats.org/drawingml/2006/main"

BLUE = "D6E4F0"   # light blue pastel (reference image)
GREEN = "D9EAD3"  # light green pastel (reference image)
BORDER = "404040" # thin dark grey border
BORDER_W = 12700  # 1 pt in EMU

def qn(ns, tag):
    return "{%s}%s" % (ns, tag)

def strip_effects(spPr):
    """Remove every effect so the card is flat, like the reference:
    effectLst, sp3d (bevel/extrusion/contour), scene3d (perspective)
    and gradFill all go. Returns nothing."""
    for tag in ("effectLst", "sp3d", "scene3d", "gradFill"):
        el = spPr.find(qn(A_NS, tag))
        if el is not None:
            spPr.remove(el)

def set_solid_fill(spPr, hexcolor):
    """Replace the fill with a flat solid pastel. Any existing fill
    (solidFill, gradFill, blipFill, pattFill) is removed first."""
    for tag in ("noFill", "solidFill", "gradFill", "blipFill",
                "pattFill", "grpFill"):
        el = spPr.find(qn(A_NS, tag))
        if el is not None:
            spPr.remove(el)
    fill = etree.Element(qn(A_NS, "solidFill"))
    clr = etree.SubElement(fill, qn(A_NS, "srgbClr"))
    clr.set("val", hexcolor)
    # insert in schema order: after xfrm/prstGeom, before a:ln
    ln = spPr.find(qn(A_NS, "ln"))
    if ln is not None:
        ln.addprevious(fill)
    else:
        spPr.append(fill)

def set_border(spPr, width=BORDER_W, color=BORDER):
    """Thin dark solid border (1 pt, #404040), like the reference.
    Any existing line is replaced."""
    ln = spPr.find(qn(A_NS, "ln"))
    if ln is not None:
        spPr.remove(ln)
    ln = etree.Element(qn(A_NS, "ln"))
    ln.set("w", str(width))
    fill = etree.SubElement(ln, qn(A_NS, "solidFill"))
    clr = etree.SubElement(fill, qn(A_NS, "srgbClr"))
    clr.set("val", color)
    # insert in schema order: after the fill, before effectLst
    eff = spPr.find(qn(A_NS, "effectLst"))
    if eff is not None:
        eff.addprevious(ln)
    else:
        spPr.append(ln)

def style_card_flat(shape, fillcolor):
    """Make one card look like the reference image: flat, rounded,
    thin dark border, solid pastel fill. No effects. Text untouched.
    (Pictures have no solid fill to set — their spPr is still
    stripped of effects and given the thin border.)"""
    spPr = shape._element.spPr
    strip_effects(spPr)
    # pictures (blipFill) keep their image; only restyle the border
    if shape.shape_type == 13:  # PICTURE
        set_border(spPr)
        return
    set_solid_fill(spPr, fillcolor)
    set_border(spPr)

# ------------------------------------------------------------------
prs = Presentation(SRC)

# =====================================================================
# Slide 7 — Proposed Methodology: descriptions removed (headings
# only, centred), diamond "current" removed. (Carried from v10/v16.)
# =====================================================================
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
meth = prs.slides[6]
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
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    for p in tf.paragraphs:
        p.alignment = PP_ALIGN.CENTER
    tf.word_wrap = True
dia = meth.shapes[12]
for p in dia.text_frame.paragraphs:
    for r in p.runs:
        if "current" in r.text:
            r.text = r.text.replace(", current", "")
print("slide 7: descriptions removed, headings only, centred; diamond 'current' removed")

# =====================================================================
# Slide 6 — Literature Review: add the 2020 publisher to [1].
# Wu et al. 2020 = Transportation Research Part B: Methodological
# (Elsevier), vol 141, pp 223-239. Cell was "2020", now
# "2020 (Transportation Research Part B, Elsevier)".
# =====================================================================
lr = prs.slides[5]
for sh in lr.shapes:
    if sh.has_table:
        cell = sh.table.cell(1, 1)
        # keep the run formatting (size/bold) — replace text only
        for p in cell.text_frame.paragraphs:
            for r in p.runs:
                if r.text.strip() == "2020":
                    r.text = "2020 (Transportation Research Part B, Elsevier)"
        print("slide 6: LR [1] publisher added:", repr(cell.text))
        break

# =====================================================================
# Flat pastel restyle — every card, every slide with cards.
# First two cards on each slide get light blue, the rest light
# green (mirrors the reference image: first two blue, rest green).
# No nudge: cards stay on the v6 grid, neatly aligned like the
# reference. Text untouched.
# =====================================================================
def darken_light_text(slide):
    """The reference image uses black text on pastel fills. Some
    cards had WHITE or very light text (it sat on a dark fill in
    v6 — e.g. the ESP32+OLED badges, the AMBULANCE box, the text
    overlaid on the maroon Results card, the TESTED pill). On a
    light pastel fill that text is unreadable, so any run whose
    explicit colour is light (luminance > 180) is set to black.
    Dark text (headings, Done/In progress, red AMBULANCE) is kept
    as-is. Runs with no explicit colour are left alone."""
    from pptx.dml.color import RGBColor
    for sh in slide.shapes:
        if not sh.has_text_frame:
            continue
        for p in sh.text_frame.paragraphs:
            for r in p.runs:
                try:
                    rgb = r.font.color.rgb
                except Exception:
                    rgb = None
                if rgb is None:
                    continue
                s = str(rgb)
                lum = (0.299 * int(s[0:2], 16)
                       + 0.587 * int(s[2:4], 16)
                       + 0.114 * int(s[4:6], 16))
                if lum > 180:
                    r.font.color.rgb = RGBColor(0x00, 0x00, 0x00)

def restyle_slide(slide, indices, label):
    """Restyle the shapes at `indices` (in order). First two get
    BLUE, the rest get GREEN."""
    for j, idx in enumerate(indices):
        fill = BLUE if j < 2 else GREEN
        style_card_flat(slide.shapes[idx], fill)
    print("%s: %d cards restyled flat (blue/green)" % (label, len(indices)))

# Slide 7 — Methodology: 12 workflow cards + 4 YES/NO pills
restyle_slide(meth, meth_cards + [16, 22, 31, 34], "slide 7")
darken_light_text(meth)

# Slide 8 — System Architecture: 5 columns + 14 inner boxes +
# ESP-NOW banner + ack bar + 3 ESP32+OLED badges + 3 housings
arch = prs.slides[7]
restyle_slide(arch,
    [6, 13, 19, 25, 44]
    + [9, 11, 12, 16, 18, 22, 24, 28, 42, 43, 47, 51, 55, 59]
    + [3, 63] + [49, 53, 57] + [30, 34, 38],
    "slide 8")
darken_light_text(arch)

# Slide 9 — Dataset / Experimental Setup: 4 flowchart cards
restyle_slide(prs.slides[8], [4, 5, 10, 12], "slide 9")
darken_light_text(prs.slides[8])

# Slide 11 — Preliminary Results: chart card, maroon card, 3 callout
# cards, 3 teal badges, 2 "+40 s" pills, TESTED pill, SIMULATION ONLY bar
pr = prs.slides[10]
restyle_slide(pr,
    [8, 9] + [57, 61, 65] + [58, 62, 66] + [69, 70, 71] + [87],
    "slide 11")
darken_light_text(pr)

# Slide 12 — Implementing Hardware: 2 photos (border only, no fill),
# 7 callout tags, bottom note box
hw = prs.slides[11]
for idx in [3, 4]:
    style_card_flat(hw.shapes[idx], BLUE)  # picture: border only
restyle_slide(hw, [7, 10, 13, 16, 19, 22, 25] + [30], "slide 12")
darken_light_text(hw)

# Slide 15 — Timeline: 6 phase cards + bottom note box
tl = prs.slides[14]
restyle_slide(tl, list(range(4, 10)) + [15], "slide 15")
darken_light_text(tl)

# ------------------------------------------------------------------
# Save, then de-duplicate zip parts (python-pptx can write a
# duplicate slide part when saving a copy — keep the last copy).
# ------------------------------------------------------------------
prs.save(OUT)
import zipfile, tempfile
tmp = tempfile.mktemp(suffix=".pptx", dir=HERE)
with zipfile.ZipFile(OUT, "r") as zin:
    infos = zin.infolist()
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
