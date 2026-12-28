"""Build the v6 AWARE progress deck (from v5, 19 slides -> 18 slides).

User instructions, 8 Dec 2026:
  1. "change the color of blue card acc to our theme"
  2. "remove the research gap enitre page"

1. The blue card is the dark-navy right card on the Preliminary
   Results slide ("Safety & advisory checks"). "Our theme" is the
   deck's Retrospect theme — orange #E48312 / maroon #BD582C.
   The card becomes the theme maroon #BD582C, and its inner
   colours are adjusted to stay readable on it:
     - "TESTED IN SIMULATION" pill: darker maroon #8A3D1F.
     - the three divider lines: lighter maroon #D98A5F.
     - "SAFE FALLBACKS" label: light peach #F5C89A (was teal,
       which is unreadable on maroon).
   Kept as they were: the mint "0", the green/grey dots, the white
   text. The top bar and the title stay as they are — only the
   card was asked to change.

2. The Research Gap slide is removed entirely. The Table of
   Contents loses its "Research Gap" entry (the two columns are
   then 7 and 7), and every slide after it is renumbered. The
   Preliminary Results slide keeps no number, as in the image it
   was drawn from.

Output: AWARE_Progress_Presentation_v6.pptx (18 slides).
Run: python3 build_v6_deck.py
"""
import shutil
import os
from pptx import Presentation
from pptx.util import Inches
from pptx.dml.color import RGBColor

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "AWARE_Progress_Presentation_v5.pptx")
OUT = os.path.join(HERE, "AWARE_Progress_Presentation_v6.pptx")

MAROON = RGBColor(0xBD, 0x58, 0x2C)
MAROON_DARK = RGBColor(0x8A, 0x3D, 0x1F)
MAROON_LIGHT = RGBColor(0xD9, 0x8A, 0x5F)
PEACH = RGBColor(0xF5, 0xC8, 0x9A)

NAVY = RGBColor(0x0F, 0x2B, 0x3D)
PILL_NAVY = RGBColor(0x1E, 0x4A, 0x5A)
DIVIDER = RGBColor(0x33, 0x56, 0x6B)
GREY_LIGHT = RGBColor(0x8A, 0x9B, 0xA8)
SOFT_WHITE = RGBColor(0xF3, 0xE2, 0xD3)

shutil.copy(SRC, OUT)
prs = Presentation(OUT)

# =====================================================================
# 1. Remove the Research Gap slide (v5 index 6, slide 7).
# =====================================================================
rg = prs.slides[6]
assert "RESEARCH GAP" in "".join(
    sh.text_frame.text for sh in rg.shapes if sh.has_text_frame), \
    "slide 7 is not Research Gap"
# A slide's <p:sld> is the root of its own part, so it has no parent;
# delete it by removing its <p:sldId> from the presentation's list.
sldIdLst = prs.slides._sldIdLst
sldIdLst.remove(sldIdLst[6])
print("removed Research Gap; slides now:", len(prs.slides))

# =====================================================================
# 2. TOC — remove the "Research Gap" entry.
# =====================================================================
toc = prs.slides[1]
removed = False
for sh in toc.shapes:
    if not sh.has_text_frame:
        continue
    tf = sh.text_frame
    for p in list(tf.paragraphs):
        if "Research Gap" in p.text:
            p._p.getparent().remove(p._p)
            removed = True
print("TOC entry removed:", removed)

# =====================================================================
# 3. Renumber the slide-number textboxes (bottom right, > 12 in, > 7 in).
#    The Preliminary Results slide has none (as in its source image),
#    so it is skipped and stays numberless.
# =====================================================================
for i, sl in enumerate(prs.slides, 1):
    for sh in sl.shapes:
        if sh.has_text_frame and sh.text_frame.text.strip().isdigit() \
                and sh.left > Inches(12) and sh.top > Inches(7):
            sh.text_frame.paragraphs[0].runs[0].text = str(i)

# The System Architecture slide never had a number textbox (it was
# missing in v5 too, so its number never showed). Add one, in the
# same place and style as the other slides' numbers (x 12.54,
# y 7.18, Times New Roman 10 pt, dark, right-aligned).
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.util import Pt
arch = prs.slides[7]
assert "SYSTEM ARCHITECTURE" in "".join(
    sh.text_frame.text for sh in arch.shapes if sh.has_text_frame), \
    "slide 8 is not System Architecture"
nb = arch.shapes.add_textbox(Inches(12.54), Inches(7.18),
                             Inches(0.31), Inches(0.12))
tf = nb.text_frame
tf.word_wrap = True
tf.vertical_anchor = MSO_ANCHOR.TOP
for m in ("margin_left", "margin_right", "margin_top", "margin_bottom"):
    setattr(tf, m, Inches(0.0))
p = tf.paragraphs[0]
p.alignment = PP_ALIGN.RIGHT
r = p.add_run()
r.text = "8"
r.font.size = Pt(10)
r.font.bold = False
r.font.color.rgb = RGBColor(0x1A, 0x1A, 0x1A)
r.font.name = "Times New Roman"
print("added missing number 8 to System Architecture")

# =====================================================================
# 4. Preliminary Results card — dark navy -> theme maroon.
#    After the deletion it is slide 11 (index 10).
# =====================================================================
pr = prs.slides[10]
assert "How the emergency corridor progressed" in "".join(
    sh.text_frame.text for sh in pr.shapes if sh.has_text_frame), \
    "slide 11 is not Preliminary Results"
changed = []
for sh in pr.shapes:
    try:
        rgb = sh.fill.fore_color.rgb
    except Exception:
        rgb = None
    if rgb == NAVY and sh.width > Inches(2.0) \
            and sh.height > Inches(4.0):
        # the big right card (the top bar's navy strip is 5.33 x 0.09,
        # so it is not touched)
        sh.fill.solid()
        sh.fill.fore_color.rgb = MAROON
        changed.append("card -> maroon")
    elif rgb == PILL_NAVY:
        sh.fill.solid()
        sh.fill.fore_color.rgb = MAROON_DARK
        changed.append("pill -> dark maroon")
    elif rgb == DIVIDER:
        sh.fill.solid()
        sh.fill.fore_color.rgb = MAROON_LIGHT
        changed.append("divider -> light maroon")
    # "SAFE FALLBACKS" label: teal text on the card -> light peach
    if sh.has_text_frame and "SAFE FALLBACKS" in sh.text_frame.text:
        for p in sh.text_frame.paragraphs:
            for r in p.runs:
                r.font.color.rgb = PEACH
        changed.append("SAFE FALLBACKS -> peach")
    # The two grey supporting lines were readable on dark navy but
    # too faint on maroon; lighten them to a soft off-white.
    if sh.has_text_frame and (
            "reported in test scenarios" in sh.text_frame.text
            or "Both trigger safe release" in sh.text_frame.text):
        for p in sh.text_frame.paragraphs:
            for r in p.runs:
                if r.font.color.rgb == GREY_LIGHT:
                    r.font.color.rgb = SOFT_WHITE
        changed.append("grey supporting line -> soft white")
print("card changes:", changed)

prs.save(OUT)
print("slides:", len(prs.slides))
print("wrote", OUT)
