"""Bake the atlas math spans with pdfLaTeX, Poppler and Pillow. Run from repo root."""
import re
import argparse
import struct
import subprocess
from pathlib import Path
from PIL import Image, ImageOps

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--presentations-only', action='store_true', help='Bake only the group presentation supplement.')
parser.add_argument('--supplement-only', action='store_true', help='Keep original Formulae.bin unchanged; generate only missing masks for supplements.')
parser.add_argument('--chapter-iv-only', action='store_true', help='Validate existing I–III, VIII and A masks and append only Chapter IV caches.')
parser.add_argument('--exercises-only', action='store_true', help='Validate previous caches and generate the exercise masks.')
args = parser.parse_args()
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
# Supplemental catalogues are independent of Lean. Keep exact IDs and
# original definition/formula validation, and deduplicate cached masks.
supplements = {}
for prefix in ['Foundation','Tensor','Group12','Group34','Group56','Presentation','Exercise']:
    rows = data/(prefix+'Supplement.tsv')
    if not rows.exists():
        continue
    ids = set()
    additional = set()
    for row in rows.read_text('utf8').splitlines():
        if not row.strip() or row.startswith('#'):continue
        id_, kind, title, statement, steps, frames = row.split('\t')
        assert id_ not in ids and (re.fullmatch(r'(?:I|II|III|IV|VIII)\.\d+\.ex\d+',id_) if prefix=='Exercise' else id_.startswith('II.' if prefix=='Presentation' else 'IV.' if prefix.startswith('Group') else 'VIII.')), id_
        assert len(frames.split(';'))==len(steps.split('~')), id_
        ids.add(id_)
        additional.update(re.findall(r'\$(.*?)\$', row))
        additional.update(frames.split(';'))
    covered = set()
    terms = set()
    for row in (data/(prefix+'Definitions.tsv')).read_text('utf8').splitlines():
        if not row.strip() or row.startswith('#'):continue
        links, term, body = row.split('\t')
        refs = links.split()
        assert refs and set(refs) <= ids and len(refs)==len(set(refs)), term
        assert term and term not in terms and body and body.count('$')%2==0, term
        terms.add(term);covered.update(refs)
        additional.update(re.findall(r'\$(.*?)\$', body))
    assert covered==ids, ids-covered
    notation = data/(prefix+'Notation.tsv')
    if notation.exists():
        for key in notation.read_text('utf8').splitlines():
            if not key.strip():continue
            assert '\t' not in key and '$' not in key
            additional.add(key)
    if prefix=='Exercise':
        model_ids=set()
        lengths={r.split('\t')[0]:len(r.split('\t')[4].split('~')) for r in rows.read_text('utf8').splitlines()}
        for row in (data/'ExerciseModels.tsv').read_text('utf8').splitlines():
            id_, nodes, edges, refs = row.split('\t')
            assert id_ not in model_ids and id_ in ids
            model_ids.add(id_)
            nodes,edges,refs=[x.split(';') for x in (nodes,edges,refs)]
            assert all(x[0] in 'srgmc' and len(x)>1 for x in nodes)
            assert all(len(e)>2 and all(0<int(i)<=len(nodes) for i in e[:2]) for e in edges)
            assert len(refs)==lengths[id_] and all(r and all(0<int(i)<=len(edges) for i in r) for r in refs)
            additional.update(x[1:] for x in nodes)
            additional.update(e[2:] for e in edges)
        assert ids==model_ids
    supplements[prefix] = additional

def cache_keys(path):
    result = set()
    blob = path.read_bytes()
    pos = 0
    while pos < len(blob):
        n,w,h = struct.unpack_from('<HHH',blob,pos); pos += 6
        assert n and w and h and pos+n+w*h <= len(blob), path
        key = blob[pos:pos+n].decode('ascii'); pos += n+w*h
        assert key not in result, key
        result.add(key)
    assert pos==len(blob), path
    return result

def bake(keys, path):
    keys = sorted(keys)
    folder = build/path.stem
    folder.mkdir(parents=True, exist_ok=True)
    if not keys:
        path.write_bytes(b'')
        return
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
    (folder/'atlas.tex').write_text(tex+r'\end{document}', encoding='ascii')
    subprocess.run(['pdflatex','-no-shell-escape','-halt-on-error','-interaction=nonstopmode','atlas.tex'], cwd=folder, check=True)
    subprocess.run(['pdftoppm','-gray','-r','216','atlas.pdf','m'], cwd=folder, check=True)
    result = bytearray()
    for i, key in enumerate(keys, 1):
        page = ImageOps.invert(Image.open(folder/f'm-{i:0{len(str(len(keys)))}}.pgm').convert('L'))
        box = page.getbbox()
        assert box and box[2]<page.width and box[3]<page.height and box[1]>0, key
        mask = page.crop(box)
        result.extend(struct.pack('<HHH',len(key),*mask.size))
        result.extend(key.encode('ascii'))
        result.extend(mask.tobytes())
    path.write_bytes(result)
    print(path.name,len(keys), 'formulae,', len(result), 'bytes')

base = data/'Formulae.bin'
if not args.exercises_only and not args.supplement_only and not args.chapter_iv_only and not args.presentations_only:
    bake(formulas,base)
seen = cache_keys(base)
for prefix, additions in supplements.items():
    missing = additions-seen
    path = data/(prefix+'Formulae.bin')
    if (args.exercises_only and prefix!='Exercise') or (args.chapter_iv_only and not prefix.startswith('Group')) or (args.presentations_only and prefix!='Presentation'):
        keys=set()
        for i in range(1,4):
            part=path if i==1 else data/(prefix+'Formulae'+str(i)+'.bin')
            if not part.exists():continue
            part_keys=cache_keys(part)
            assert not (keys & part_keys)
            keys.update(part_keys)
        assert keys==missing, missing-keys
        seen.update(keys)
        continue
    bake(missing,path)
    if prefix == 'Tensor' or prefix.startswith('Group'):
        blob = path.read_bytes()
        chunks = [bytearray()]
        pos = 0
        while pos < len(blob):
            n,w,h = struct.unpack_from('<HHH',blob,pos)
            end = pos+6+n+w*h
            if chunks[-1] and len(chunks[-1])+end-pos > 500000:
                chunks.append(bytearray())
            chunks[-1].extend(blob[pos:end])
            pos = end
        assert len(chunks)<=3, 'Register additional supplemental cache files in the loader'
        keys = set()
        for i in range(3):
            part = path if i==0 else data/(prefix+'Formulae'+str(i+1)+'.bin')
            if i>=len(chunks) and prefix.startswith('Group'):
                if part.exists():part.unlink()
                continue
            part.write_bytes(chunks[i] if i<len(chunks) else b'')
            part_keys = cache_keys(part)
            assert not (keys & part_keys)
            keys.update(part_keys)
            print(part.name, len(part_keys), 'formulae,', part.stat().st_size, 'bytes')
    else:
        keys = cache_keys(path)
    assert keys==missing, missing-keys
    seen.update(keys)

# Small notation corrections to older proof detail lines may be supplied by a
# supplemental mask instead of rebuilding the entire legacy texture.
assert formulas <= seen, formulas-seen
# Guard the production texture mask limit; every prior and new authored key
# must fit rather than being silently dropped by the renderer.
mask_keys=set()
area=0
for prefix in ['','Foundation','Tensor','Group12','Group34','Group56','Presentation','Exercise']:
    for i in range(1,4):
        path=data/(prefix+'Formulae'+('' if i==1 else str(i))+'.bin')
        if not path.exists():continue
        blob=path.read_bytes()
        pos=0
        while pos<len(blob):
            n,w,h=struct.unpack_from('<HHH',blob,pos);pos+=6
            assert n and 0<w<=1800 and 0<h<=200 and pos+n+w*h<=len(blob),path
            key=blob[pos:pos+n].decode('ascii');pos+=n+w*h
            if key not in mask_keys:
                mask_keys.add(key);area+=w*h
assert seen <= mask_keys and area<=20_000_000, (len(mask_keys),area)
print('Verified combined mask budget:',len(mask_keys),'formulae,',area,'pixels')
