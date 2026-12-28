"""Build the v7 AWARE progress deck (from v6, 18 slides -> 18 slides).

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

Method (paste-and-adjust, no rebuild):
  Copy v6 and adjust the EXISTING shapes in place. No text is
  changed, no shape is added or deleted, no slide is added or
  removed. Only the four slides the user named are touched, and
  only these first: Literature Review (6), Proposed Methodology
  — Workflow (7), System Architecture (8), Timeline (15).
  Preliminary Results (11) and Implementing Hardware (12) are
  left exactly as v6 for now.

  What "improve the cards" means here:
  1. Hand-made placement: the cards were on a machine-perfect
     grid (identical widths, identical gaps, perfectly centred).
     Each card is nudged a few hundredths of an inch off that
     grid and its width/height varied a touch, so the layout
     reads as placed by hand, not by a machine. Nudges are
     small (0.01–0.05 in) and seeded, so nothing overlaps and
     nothing leaves the slide.
  2. PowerPoint's own card properties: a subtle outer shadow
     and a slight 3D bevel are added to the main cards, using
     the native OOXML elements (a:effectLst / a:sp3d) that
     PowerPoint itself writes. These are explicit in the file,
     so LibreOffice (the PDF renderer) and PowerPoint show the
     same visual — no renderer-supplied effect is relied on.
  3. The LR table is nudged off-centre and its row heights are
     varied a touch, so it reads as laid out by hand.

PPTX == PDF check: after building, render with LibreOffice
headless and inspect the changed slides; the render must show
the same shadows, bevels, positions and text as the PPTX.

Output: AWARE_Progress_Presentation_v7.pptx (18 slides).
Run: python3 build_v7_deck.py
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
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v7.pptx")

A_NS = "http://schemas.openxmlformats.org/drawingml/2006/main"
P_NS = "http://schemas.openxmlformats.org/presentationml/2006/main"


def qn(ns, tag):
    return "{%s}%s" % (ns, tag)


# ---------------------------------------------------------------------
# PowerPoint-native card properties: subtle shadow + slight 3D bevel.
# Both are explicit OOXML in the file (a:effectLst / a:sp3d), the
# same elements PowerPoint writes, so LibreOffice and PowerPoint
# render the same visual.
# ---------------------------------------------------------------------
def add_shadow(spPr):
    """Add a subtle outer shadow to a shape's <p:spPr>.

    Note: python-pptx writes an EMPTY <a:effectLst/> into many
    shapes' spPr already, so "effectLst exists" does NOT mean a
    shadow exists. Reuse the existing element (or create one in
    the right position) and add the outerShdw child to it.
    """
    eff = spPr.find(qn(A_NS, "effectLst"))
    if eff is None:
        eff = etree.Element(qn(A_NS, "effectLst"))
        ln = spPr.find(qn(A_NS, "ln"))
        if ln is not None:
            ln.addnext(eff)
        else:
            fill = None
            for child in spPr:
                if child.tag in (qn(A_NS, "noFill"), qn(A_NS, "solidFill"),
                                 qn(A_NS, "gradFill"), qn(A_NS, "blipFill"),
                                 qn(A_NS, "pattFill"), qn(A_NS, "grpFill")):
                    fill = child
                    break
            if fill is not None:
                fill.addnext(eff)
            else:
                spPr.insert(0, eff)
    if eff.find(qn(A_NS, "outerShdw")) is not None:
        return False
    shdw = etree.SubElement(eff, qn(A_NS, "outerShdw"))
    shdw.set("blurRad", "57150")   # 4.5 pt blur
    shdw.set("dist", "38100")      # 3 pt offset
    shdw.set("dir", "5400000")     # 90 degrees = straight down
    shdw.set("rotWithShape", "0")
    clr = etree.SubElement(shdw, qn(A_NS, "srgbClr"))
    clr.set("val", "000000")
    alpha = etree.SubElement(clr, qn(A_NS, "alpha"))
    alpha.set("val", "25000")      # ~25% black
    return True


def add_bevel(spPr):
    """Add a slight 3D bevel to a shape's <p:spPr>."""
    if spPr.find(qn(A_NS, "sp3d")) is not None:
        return False
    sp3d = etree.SubElement(spPr, qn(A_NS, "sp3d"))
    bev = etree.SubElement(sp3d, qn(A_NS, "bevelT"))
    bev.set("w", "63500")   # 5 pt
    bev.set("h", "63500")
    bev.set("prst", "angle")
    # sp3d goes last in <p:spPr> (after effectLst), which the
    # append already gives us.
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
# main workflow boxes: the 4 numbered steps (idx 5,6,8,10), the two
# decision diamonds (12, 29) and the outcome boxes (17,19,23,25,32,35)
meth_cards = [5, 6, 8, 10, 12, 17, 19, 23, 25, 29, 32, 35]
for idx in meth_cards:
    sh = meth.shapes[idx]
    dx = rng.uniform(-0.04, 0.04)
    dy = rng.uniform(-0.02, 0.03)
    dw = rng.uniform(-0.03, 0.03)
    nudge(sh, dx, dy, dw, 0.0)
    spPr = sh._element.spPr
    add_shadow(spPr)
    add_bevel(spPr)
# YES/NO pills: nudge only, no bevel (they are small)
for idx in [16, 22, 31, 34]:
    sh = meth.shapes[idx]
    nudge(sh, rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02))
print("slide 7: workflow cards nudged, shadow + bevel added")

# =====================================================================
# Slide 8 — System Architecture: the five column cards and their
# inner boxes. Nudge each column off the perfect grid, vary widths
# a touch, add shadow + bevel to the column cards and inner boxes.
# The traffic-light dots and the banner/ack bars are left alone.
# =====================================================================
arch = prs.slides[7]
# the five white column cards (idx 6, 13, 19, 25, 44) and their
# header bars (7, 14, 20, 26, 45)
arch_cards = [6, 13, 19, 25, 44]
for idx in arch_cards:
    sh = arch.shapes[idx]
    dx = rng.uniform(-0.05, 0.05)
    dy = rng.uniform(-0.02, 0.02)
    dw = rng.uniform(-0.04, 0.04)
    nudge(sh, dx, dy, dw, 0.0)
    spPr = sh._element.spPr
    add_shadow(spPr)
    add_bevel(spPr)
# inner content boxes (a selection, by index from the dump)
inner = [9, 11, 12, 16, 18, 22, 24, 28, 42, 43, 47, 51, 55, 59]
for idx in inner:
    sh = arch.shapes[idx]
    dx = rng.uniform(-0.03, 0.03)
    dy = rng.uniform(-0.02, 0.02)
    nudge(sh, dx, dy)
    spPr = sh._element.spPr
    add_shadow(spPr)
# the ESP-NOW banner and the acknowledgements bar: shadow only
for idx in [3, 63]:
    sh = arch.shapes[idx]
    nudge(sh, rng.uniform(-0.02, 0.02), rng.uniform(-0.01, 0.01))
    add_shadow(sh._element.spPr)
print("slide 8: architecture columns nudged, shadow + bevel added")

# =====================================================================
# Slide 15 — Timeline: the six phase cards in a snake. They are
# identical boxes on a perfect grid (same size, even gaps). Nudge
# each card off the grid, vary widths a touch, add shadow + bevel.
# The orange connector arrows are left where they are (they join
# the cards), and the bottom note box gets a nudge + shadow.
# Text untouched.
# =====================================================================
tl = prs.slides[14]
# phase cards [4..9]
for idx in range(4, 10):
    sh = tl.shapes[idx]
    dx = rng.uniform(-0.05, 0.05)
    dy = rng.uniform(-0.03, 0.03)
    dw = rng.uniform(-0.04, 0.04)
    nudge(sh, dx, dy, dw, 0.0)
    spPr = sh._element.spPr
    add_shadow(spPr)
    add_bevel(spPr)
# bottom note box [15]: nudge + shadow
nudge(tl.shapes[15], rng.uniform(-0.03, 0.03), rng.uniform(-0.02, 0.02))
add_shadow(tl.shapes[15]._element.spPr)
print("slide 15: timeline phase cards nudged, shadow + bevel added")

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
