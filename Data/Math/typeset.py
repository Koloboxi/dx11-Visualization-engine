"""Bake the atlas math spans with pdfLaTeX, Poppler and Pillow. Run from repo root."""
import re
import struct
import subprocess
from pathlib import Path
from PIL import Image, ImageOps

data = Path(__file__).parent.resolve()
build = Path('intermediate/formulas').resolve()
build.mkdir(parents=True, exist_ok=True)
cards = {}
formulas = set()
for line in (data/'Atlas.lean').read_text('utf8').splitlines():
    if not line.startswith('--@ '):
        continue
    id_, kind, title, statement, steps, *nodes = line[4:].split('|')
    assert id_ not in cards and len(nodes) == 3
    cards[id_] = steps.count('~')+1
    formulas.update(re.findall(r'\$(.*?)\$', line))
    formulas.update(nodes)
covered = set()
terms = set()
for row in (data/'Definitions.tsv').read_text('utf8').splitlines():
    ids, term, body = row.split('\t')
    refs = ids.split()
    assert refs and set(refs) <= cards.keys() and len(refs)==len(set(refs)), term
    assert term and term not in terms and body and body.count('$')%2==0, term
    terms.add(term)
    covered.update(refs)
    formulas.update(re.findall(r'\$(.*?)\$',body))
assert covered == set(cards), set(cards)-covered
details = set()
for row in (data/'Details.tsv').read_text('utf8').splitlines():
    id_, *steps = row.split('\t')
    assert id_ not in details and len(steps) == cards[id_], id_
    details.add(id_)
    for step in steps:
        for tex in step.split('#',1)[0].split(';'):
            assert tex.strip(), id_
            formulas.add(tex.strip())
assert details == set(cards)
for row in (data/'Scenes.tsv').read_text('utf8').splitlines():
    id_, preset, frames = row.split('\t')
    assert cards.pop(id_) == len(frames.split(';')), id_
    formulas.update(frames.split(';'))
assert not cards
for row in (data/'Models.tsv').read_text('utf8').splitlines():
    id_, model, symbols = row.split('\t')
    formulas.update(symbols.split(';'))
formulas.update(r'\cdots;\delta;\alpha;G\times X;\ker u;\ker v;\ker w;\mathrm{coker}\,u;\mathrm{coker}\,v;\mathrm{coker}\,w;g^{-1};g^2;gx;g^2x;g^{-1}x;g;h;X;G;e;Gx;Gy;Gz;1/2;[0,1]'.split(';'))
formulas.update(r'\mathbb{R};\mathbb{Z};\mathbb{Q};\mathbb{C};\mathbb{N};\mathbb{F};\mathrm{Sym}(X);A\coprod B'.split(';'))
keys = sorted(formulas)
tex = r"""\documentclass{article}
\usepackage{amsmath,amssymb}
\pagestyle{empty}
\setlength{\textwidth}{450pt}
\pdfpagewidth=470pt
\pdfpageheight=60pt
\hoffset=-64pt
\voffset=-78pt
\headheight=0pt
\headsep=0pt
\topmargin=0pt
\oddsidemargin=0pt
\begin{document}
"""
for key in keys:
    tex += r'\noindent\rule{0pt}{30pt}$'+key+r'$\newpage'+'\n'
(build/'atlas.tex').write_text(tex+r'\end{document}', encoding='ascii')
subprocess.run(['pdflatex','-no-shell-escape','-halt-on-error','-interaction=nonstopmode','atlas.tex'], cwd=build, check=True)
subprocess.run(['pdftoppm','-gray','-r','216','atlas.pdf','m'], cwd=build, check=True)
result = bytearray()
for i, key in enumerate(keys, 1):
    page = ImageOps.invert(Image.open(build/f'm-{i:0{len(str(len(keys)))}}.pgm').convert('L'))
    box = page.getbbox()
    assert box and box[2]<page.width and box[3]<page.height and box[1]>0, key
    mask = page.crop(box)
    result.extend(struct.pack('<HHH',len(key),*mask.size))
    result.extend(key.encode('ascii'))
    result.extend(mask.tobytes())
(data/'Formulae.bin').write_bytes(result)
print(len(keys), 'formulae,', len(result), 'bytes')
