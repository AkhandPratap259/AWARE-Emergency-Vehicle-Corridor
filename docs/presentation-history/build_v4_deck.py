"""Build the v4 AWARE progress deck (from v3, 19 slides -> 19 slides).

User instruction, 8 Dec 2026: "the pdf and ppt itself are the two
different visuals — always draw the pdf with the same tools that
powerpoint support."

The v3 PDF (rendered by LibreOffice) and the v3 PPTX (opened in
PowerPoint) did not look the same. Two things in v3 relied on
rendering behaviour that differs between the two:

  1. The Literature Review table's grid came from a table STYLE
     ("Table Grid"). LibreOffice drew the grid; PowerPoint may not
     apply that style the same way, so the table can appear
     borderless in PowerPoint. Fix: every cell now carries its own
     explicit black border in the file (a:lnL / a:lnR / a:lnT /
     a:lnB, 1 pt, set in the correct schema order, before the fill),
     so the grid is in the drawing itself and does not depend on
     any style.
  2. The dashed ESP-NOW fan-out arrows on the System Architecture
     slide had their DrawingML children in the wrong order: the
     arrowhead (a:tailEnd) was appended before the dash
     (a:prstDash). The schema order for a:ln is prstDash before
     headEnd/tailEnd; LibreOffice tolerated the wrong order,
     PowerPoint may not. Fix: the two dashed drop arrows are
     redrawn with the dash before the arrowhead.

Everything else in v3 already uses PowerPoint-native drawing only:
autoshapes (rounded rectangles, diamonds, arrows, ovals), text
boxes, and pictures. No font glyphs are used for arrows or bullets;
no table style is relied on for borders after this fix.

Standing rule for every future deck (recorded in AGENTS.md too):
draw with PowerPoint-native tools only — autoshapes, explicit cell
borders, correct a:ln child order — and never rely on a renderer
to supply a border, a dash, or an arrowhead.

Output: AWARE_Progress_Presentation_v4.pptx (19 slides).
Run: python3 build_v4_deck.py
"""
import shutil
import os
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE, MSO_CONNECTOR
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.oxml.ns import qn

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "AWARE_Progress_Presentation_v3.pptx")
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v4.pptx")

DARK = RGBColor(0x1A, 0x1A, 0x1A)
BLUE = RGBColor(0x2E, 0x75, 0xB6)

shutil.copy(SRC, OUT)
prs = Presentation(OUT)

# =====================================================================
# 1. Literature Review table — explicit borders on every cell.
#    a:tcPr child order is lnL, lnR, lnT, lnB, then the fill, so the
#    borders are inserted before any existing fill element.
# =====================================================================
lr = prs.slides[5]
tbl_shape = None
for sh in lr.shapes:
    if sh.has_table:
        tbl_shape = sh
        break
assert tbl_shape is not None, "LR table not found"
tbl = tbl_shape.table

ORDER = ["lnL", "lnR", "lnT", "lnB"]


def set_cell_border(cell, width_pt=1.0, color="000000"):
    tcPr = cell._tc.get_or_add_tcPr()
    # remove any existing border elements so we do not duplicate them
    for tag in ORDER:
        for el in tcPr.findall(qn("a:" + tag)):
            tcPr.remove(el)
    # insert in schema order, before the fill (solidFill etc.)
    # find the insertion point: just before the first fill element,
    # or at the end if there is no fill yet.
    fill_el = None
    for child in tcPr:
        if child.tag.endswith("}solidFill") or \
                child.tag.endswith("}noFill") or \
                child.tag.endswith("}gradFill") or \
                child.tag.endswith("}blipFill"):
            fill_el = child
            break
    for tag in ORDER:
        ln = tcPr.makeelement(
            qn("a:" + tag),
            {"w": str(int(width_pt * 12700)), "cap": "flat"})
        solid = ln.makeelement(qn("a:solidFill"), {})
        clr = solid.makeelement(qn("a:srgbClr"), {"val": color})
        solid.append(clr)
        ln.append(solid)
        if fill_el is not None:
            fill_el.addprevious(ln)
        else:
            tcPr.append(ln)


for row in tbl.rows:
    for cell in row.cells:
        set_cell_border(cell, 1.0)
print("LR table: explicit borders on",
      sum(len(r.cells) for r in tbl.rows), "cells")

# =====================================================================
# 2. System Architecture — redraw the two dashed drop arrows with the
#    dash before the arrowhead (correct a:ln child order).
#    The fan-out is: banner -> vertical dashed line -> horizontal
#    dashed line -> two dashed arrows dropping into column 4 (Signal
#    Controller, centre x 9.115) and column 5 (Vehicle Advisories,
#    centre x 11.57). The vertical/horizontal dashed LINES are fine
#    (they only carry a:prstDash). Only the two ARROWS need fixing:
#    delete them and redraw.
# =====================================================================
arch = prs.slides[8]
# The two dashed arrows are connectors whose a:ln carries both a
# prstDash and a tailEnd. Remove every connector on this slide whose
# line has a tailEnd (the two drop arrows), then redraw them.
for sh in list(arch.shapes):
    if sh.shape_type == 9:  # LINE / connector
        ln = sh.line._get_or_add_ln()
        tail = ln.find(qn("a:tailEnd"))
        dash = ln.find(qn("a:prstDash"))
        if tail is not None and dash is not None:
            sh._element.getparent().remove(sh._element)
            print("removed a dashed arrow connector")


def dashed_arrow(x, y1, y2, color=BLUE, width=1.5):
    """A dashed vertical arrow, drawn the way PowerPoint draws one:
    a straight connector whose a:ln carries prstDash BEFORE tailEnd."""
    cn = arch.shapes.add_connector(MSO_CONNECTOR.STRAIGHT,
                                   Inches(x), Inches(y1),
                                   Inches(x), Inches(y2))
    cn.line.color.rgb = color
    cn.line.width = Pt(width)
    ln = cn.line._get_or_add_ln()
    ln.append(ln.makeelement(qn("a:prstDash"), {"val": "dash"}))
    ln.append(ln.makeelement(qn("a:tailEnd"),
                             {"type": "triangle", "w": "med",
                              "len": "med"}))
    cn.shadow.inherit = False
    return cn


dashed_arrow(9.115, 2.89, 2.94)
dashed_arrow(11.57, 2.89, 2.94)
print("redrew the two dashed drop arrows (dash before arrowhead)")

prs.save(OUT)
print("slides:", len(prs.slides))
print("wrote", OUT)
