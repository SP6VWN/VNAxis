#!/usr/bin/env python3
"""SP6VWN VNA, 2026-12-21. DeepVNA bitmap-table generator.
GPL-3.0-or-later. Bitmap licenses: LICENSES/FONTS-LICENSE.md.
Default mode reproduces the header from editable rasters and the encoding recipe.
Use --repack to regenerate the recipe after editing rasters.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BOARD = ROOT / 'NANOVNA_F_V2'
ORIGINAL = BOARD / 'dt_fonts_x15.c'
HEADER = BOARD / 'dt_fonts_deepvna_compact.h'
RECIPE = Path(__file__).with_name('deepvna_font_recipe.json')


def parse_tables(text):
    text = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)
    pattern = (r'static const dt_glyph_t (dt_font_\w+)_g\[\] = \{(.*?)\};\s*'
               r'static const uint8_t \1_b\[[^\]]*\] = \{(.*?)\};\s*'
               r'const dt_font_t \1 = \{[^,]+,[^,]+,(.*?)\};')
    tables = {}
    for name, g, b, meta in re.findall(pattern, text, re.S):
        glyphs = [tuple(int(v.strip(), 0) for v in x.split(','))
                  for x in re.findall(r'\{([^}]+)\}', g)]
        bitmap = bytes(int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', b))
        metadata = tuple(int(x.strip(), 0) for x in meta.split(','))
        assert len(glyphs) == metadata[1] - metadata[0] + 1
        tables[name] = (glyphs, bitmap, metadata)
    if len(tables) != 9:
        raise ValueError(f'Expected nine tables, got {len(tables)}')
    return tables


def read_rasters():
    # The legacy outer #else still contains all original rasters, with PL
    # additions controlled by nested DT_DEEPVNA conditions.
    src = ORIGINAL.read_text().split('#else', 1)[1].rsplit('#endif', 1)[0]
    plain = subprocess.check_output(['gcc', '-E', '-P', '-DDT_DEEPVNA', '-x', 'c', '-'],
                                    input=src.encode()).decode()
    return parse_tables(plain)


def decode(blob, kind, offset, n):
    raw, pix, recipe = [], [], []
    i, left, dist = offset, 0, 0
    while len(pix) < n:
        if kind >= 2:
            if not left:
                tok = blob[i]; i += 1
                if tok < 128:
                    left, dist = tok + 1, 0
                else:
                    left, dist = tok - 128 + 3, blob[i] + 1; i += 1
                recipe.append([left, dist])
            if dist:
                assert dist <= len(raw)
                v = raw[-dist]
            else:
                v = blob[i]; i += 1
            left -= 1
        else:
            v = blob[i]; i += 1
        raw.append(v)
        if kind & 1:
            pix.extend([v >> 4] * ((v & 15) + 1))
        else:
            pix.extend((v >> 4, v & 15))
    assert left == 0
    return pix[:n], bytes(raw), i, recipe


def reconstruct_recipe(original, compact):
    assert original.keys() == compact.keys()
    recipes = {}
    checked = 0
    for name, (g, b, m) in compact.items():
        og, ob, om = original[name]
        assert m[:4] == om[:4] and m[4] == 2 and len(g) == len(og)
        seq, pos = [], 0
        for (off, w, h, xo, yo, adv), (old_off, *old_metrics) in zip(g, og):
            assert tuple(old_metrics) == (w, h, xo, yo, adv)
            assert off & 0x3fff == pos
            if not w*h:
                assert off >> 14 == 0
                seq.append(None); continue
            kind = off >> 14
            pix, raw, pos, tokens = decode(b, kind, pos, w*h)
            oldpix, _, _, _ = decode(ob, om[-1], old_off, w*h)
            assert oldpix == pix, (name, off)
            seq.append({'kind': kind,
                        'runs': [((v & 15)+1) for v in raw] if kind & 1 else [],
                        'pad': raw[-1] & 15 if not kind & 1 and w*h % 2 else 0,
                        'lz': tokens})
            checked += 1
        assert pos == len(b)
        recipes[name] = seq
    print(f'PASS {checked} non-empty glyphs: source and compact pixels/metrics identical')
    return recipes


def raw_bytes(pix, rec):
    if rec['kind'] & 1:
        pos, raw = 0, bytearray()
        for n in rec['runs']:
            assert 1 <= n <= 16 and pos + n <= len(pix)
            v = pix[pos]
            if any(x != v for x in pix[pos:pos+n]):
                raise ValueError('Edited raster no longer matches recipe; use --repack')
            raw.append((v << 4) | (n-1)); pos += n
        assert pos == len(pix)
        return bytes(raw)
    p = pix + ([rec['pad']] if len(pix) % 2 else [])
    return bytes((p[i] << 4) | p[i+1] for i in range(0, len(p), 2))


def encode(pix, rec):
    raw = raw_bytes(pix, rec)
    if rec['kind'] < 2:
        return raw
    pos, out = 0, bytearray()
    for n, dist in rec['lz']:
        assert pos+n <= len(raw)
        if dist:
            assert 3 <= n <= 130 and 1 <= dist <= min(256,pos)
            if any(raw[i] != raw[i-dist] for i in range(pos,pos+n)):
                raise ValueError('Edited raster no longer matches LZ recipe; use --repack')
            out.extend((128+n-3, dist-1))
        else:
            assert 1 <= n <= 128
            out.append(n-1); out.extend(raw[pos:pos+n])
        pos += n
    assert pos == len(raw)
    return bytes(out)


def lz_recipe(raw):
    # Deterministic greedy compressor for future edits, not used for RC1.
    p, start, tokens = 0, 0, []
    while p < len(raw):
        best, bd = 0, 0
        for d in range(1, min(p,256)+1):
            n = 0
            while n < min(130,len(raw)-p) and raw[p+n] == raw[p+n-d]:
                n += 1
            if n > best:
                best, bd = n, d
        if best >= 3:
            if p > start: tokens.append([p-start,0])
            tokens.append([best,bd]); p += best; start = p
        else:
            p += 1
            if p-start == 128: tokens.append([128,0]); start=p
    if p>start: tokens.append([p-start,0])
    return tokens


def repack(pix):
    runs = []
    pos = 0
    while pos < len(pix):
        n=1
        while n<16 and pos+n<len(pix) and pix[pos+n]==pix[pos]: n+=1
        runs.append(n);pos+=n
    candidates=[]
    for kind in (0,1,2,3):
        rec={'kind':kind,'runs':runs if kind&1 else [],'pad':0,'lz':[]}
        if kind>=2: rec['lz']=lz_recipe(raw_bytes(pix,rec))
        candidates.append(rec)
    return min(candidates,key=lambda r: len(encode(pix,r)))


def generate(original, recipes, new_recipe=False):
    lines=['/* Lossless generated DeepVNA bitmap tables; original font attribution in dt_fonts.h. */']
    checked=0
    result={}
    for name,(glyphs,blob,meta) in original.items():
        seq=[]; data=bytearray(); result[name]=seq
        lines.append(f'static const dt_glyph_t {name}_g[] = {{')
        for j,(off,w,h,xo,yo,adv) in enumerate(glyphs):
            if len(data)>=16384: raise ValueError(f'{name} exceeds 14-bit offset')
            pos=len(data)
            if w*h:
                pix,_,_,_=decode(blob,meta[-1],off,w*h)
                rec=repack(pix) if new_recipe else recipes[name][j]
                seq.append(rec); kind=rec['kind']; code=encode(pix,rec)
                check,_,end,_=decode(code,kind,0,w*h)
                assert check==pix and end==len(code)
                data.extend(code); pos |= kind<<14;checked+=1
            else: seq.append(None)
            lines.append(f'  {{{pos},{w},{h},{xo},{yo},{adv}}},')
        if len(data)>16384: raise ValueError(f'{name} exceeds 14-bit offset')
        lines.append('};'); lines.append(f'static const uint8_t {name}_b[] = {{')
        for i in range(0,len(data),24): lines.append('  '+','.join(f'0x{v:02x}' for v in data[i:i+24])+',')
        lines.append('};')
        first,last,height,ascent,_=meta
        lines.append(f'const dt_font_t {name} = {{{name}_g, {name}_b, 0x{first:02x}, 0x{last:02x}, {height}, {ascent}, 2}};')
    print(f'PASS generated and independently decoded {checked} glyphs')
    return '\n'.join(lines)+'\n',result


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--recover-recipe',action='store_true',help='Recover exact encoding recipe from historical header, validating original raster pixels.')
    p.add_argument('--repack',action='store_true',help='Generate new recipe for edited source rasters; requires fresh qualification.')
    p.add_argument('--output',type=Path,help='Output new header; default compares with existing release header.')
    a=p.parse_args(); original=read_rasters()
    if a.recover_recipe:
        recipe=reconstruct_recipe(original,parse_tables(HEADER.read_text()))
        RECIPE.write_text(json.dumps(recipe,separators=(',',':'))+'\n')
    else: recipe={} if a.repack else json.loads(RECIPE.read_text())
    text,rr=generate(original,recipe,a.repack)
    if a.repack:
        if not a.output: p.error('--repack requires --output')
        a.output.with_suffix('.recipe.json').write_text(json.dumps(rr,separators=(',',':'))+'\n')
    if a.output: a.output.write_text(text)
    else:
        assert text.encode()==HEADER.read_bytes(),'Generated header differs from release header'
        print('PASS byte-identical regenerated header')

if __name__=='__main__': main()
