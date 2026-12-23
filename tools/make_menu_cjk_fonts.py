"""Builds small TrueType (glyf) fonts with only the Chinese / Korean characters the in-game menu
uses, from Android's Noto Sans CJK (a CFF2 variable font that stb_truetype cannot read)."""
import csv, re, sys
from fontTools.ttLib import TTCollection
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.fontBuilder import FontBuilder

SP = sys.argv[1]
import os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/'
GUIDE = ROOT + 'app/src/main/assets/trophy_guide.csv'  # the trophies' names and descriptions
INC = ROOT + 'app/src/main/cpp/gpu/shim/bbport_menu_text.inc'
OUT = ROOT + 'app/src/main/assets/fonts/'
LIT = r'"((?:[^"\\]|\\.)*)"'
rows = [re.findall(LIT, line) for line in open(INC, encoding='utf-8') if line.strip().startswith('{"')]
cols = {'zh': 2, 'ko': 3}
faces = {'zh': 2, 'ko': 1}
import os
os.makedirs(OUT, exist_ok=True)
coll = TTCollection(SP + 'cjk.ttc')
for lang, col in cols.items():
    chars = set()
    for r in rows:
        if len(r) > col:
            chars |= {c for c in r[col] if ord(c) > 0x2000}
    guide = csv.DictReader(l for l in open(GUIDE, encoding='utf-8') if not l.startswith('#'))
    for r in guide:
        chars |= {c for k in ('Nome_', 'Descricao_') for c in r[k + lang.upper()] if ord(c) > 0x2000}
    src = coll.fonts[faces[lang]]
    inst = src  # the glyphs are drawn at weight 400 (instancing this CFF2 font fails in new fontTools)
    cmap = inst.getBestCmap()
    gs = inst.getGlyphSet(location={'wght': 400})
    upm = inst['head'].unitsPerEm
    order = ['.notdef']
    glyphs = {'.notdef': TTGlyphPen(None).glyph()}
    metrics = {'.notdef': (upm, 0)}
    mapping = {}
    for c in sorted(chars):
        gname = cmap.get(ord(c))
        if not gname:
            continue
        name = 'u%04X' % ord(c)
        pen = TTGlyphPen(None)
        gs[gname].draw(Cu2QuPen(pen, max_err=1.0, reverse_direction=True))
        glyphs[name] = pen.glyph()
        order.append(name)
        metrics[name] = (inst['hmtx'][gname][0], 0)
        mapping[ord(c)] = name
    fb = FontBuilder(upm, isTTF=True)
    fb.setupGlyphOrder(order)
    fb.setupCharacterMap(mapping)
    fb.setupGlyf(glyphs)
    for n in order:
        g = glyphs[n]
        g.recalcBounds(fb.font['glyf'])
        metrics[n] = (metrics[n][0], getattr(g, 'xMin', 0))
    fb.setupHorizontalMetrics(metrics)
    hhea = inst['hhea']
    fb.setupHorizontalHeader(ascent=hhea.ascent, descent=hhea.descent)
    fb.setupNameTable({'familyName': 'SotC Menu ' + lang.upper(), 'styleName': 'Regular'})
    fb.setupOS2(sTypoAscender=hhea.ascent, sTypoDescender=hhea.descent, usWinAscent=hhea.ascent,
                usWinDescent=-hhea.descent)
    fb.setupPost()
    path = OUT + 'sotc_menu_%s.ttf' % lang
    fb.save(path)
    print(lang, len(mapping), 'chars', os.path.getsize(path), 'bytes')
