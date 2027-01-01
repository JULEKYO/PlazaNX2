#!/usr/bin/env python3
"""Generate Plaza Japanese bitmap glyphs (SIL OFL 1.1 derivative).
Requires Pillow and fontTools; takes a local Noto Sans CJK JP Regular font.
For the source TTC use --index 0, not the Chinese/Korean faces.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
import argparse, base64, hashlib, unicodedata

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("font",type=Path)
parser.add_argument("output",type=Path)
parser.add_argument("--index",type=int,default=0)
a=parser.parse_args()
EM=24
CHUNK=350
font=ImageFont.truetype(str(a.font),EM,index=a.index)
tt=TTFont(a.font,fontNumber=a.index)
assert font.getname()==("Noto Sans CJK JP","Regular"),font.getname()
cmap=tt.getBestCmap()
assert cmap
# Every mapped JIS X 0208 double-byte character plus full-width/half-width kana,
# Japanese punctuation and a few practical name variants outside the standard.
jis=set()
for r in range(0xa1,0xff):
    for c in range(0xa1,0xff):
        try: s=bytes([r,c]).decode("euc_jp")
        except UnicodeDecodeError: continue
        if len(s)==1: jis.add(ord(s))
chars=jis|set(range(0x3000,0x3100))|set(range(0x31f0,0x3200))|set(range(0xff00,0xffa0))
chars|={ord(x) for x in "髙﨑神𠮷𠮟𩸽㐂邉邊辻塚羽都福﨔﨑"}
# Include only mapped codepoints, never draw tofu for unmapped Unicode.
# Don't duplicate ASCII or pre-existing Polish/Latin characters.
chars=sorted(cp for cp in chars if cp in cmap and cp>=0x80 and unicodedata.category(chr(cp)) not in {"Cc","Cn","Cf"})
missing=jis-set(chars)
assert not any("CJK UNIFIED IDEOGRAPH" in unicodedata.name(chr(cp),"") for cp in missing), sorted(missing)
rows=[];max_enc=0
for cp in chars:
    ch=chr(cp)
    x0,y0,x1,y1=font.getbbox(ch,anchor="ls")
    w,h=x1-x0,y1-y0
    adv=round(font.getlength(ch)*64)
    assert 0<=adv<65536 and w<=64 and h<=64
    image=Image.new("L",(w,h),0)
    if w and h:
        ImageDraw.Draw(image).text((-x0,-y0),ch,font=font,fill=255,anchor="ls")
    bbox=image.getbbox()
    if bbox:
        dx,dy,right,bottom=bbox
        x0+=dx;y0+=dy
        image=image.crop(bbox);w,h=image.size
    else:
        w=h=0
    assert -128<=x0<128 and -128<=y0<128
    vals=[(x*3+127)//255 for x in image.getdata()] if w and h else []
    packed=bytearray((len(vals)+3)//4)
    for i,alpha in enumerate(vals): packed[i//4]|=alpha<<(6-2*(i%4))
    enc=base64.b64encode(packed).decode("ascii");max_enc=max(max_enc,len(enc))
    rows.append((cp,len(enc),x0,y0,w,h,adv,enc))
out=a.output;out.mkdir(parents=True,exist_ok=True)
for old in out.glob("jp_*.inc"):old.unlink()
head=out/"plaza_jp_font.inc"
lines=["/* Plaza Japanese bitmap derivative: SIL Open Font License 1.1.",
       " * Generated from Noto Sans CJK JP Regular; see licenses/PLAZA-JP-OFL.txt.",
       f" * Source SHA256: {hashlib.sha256(a.font.read_bytes()).hexdigest()}",
       f" * Source font: {tt['name'].getDebugName(5)}; Pillow em={EM}.",
       f" * Unicode coverage: {len(chars)} glyphs, including {len(jis)-len(missing)} of {len(jis)} JIS X 0208 characters. */",
       f"#define PLZ_JP_COUNT {len(rows)}u",
       f"#define PLZ_JP_MAX_ENCODED {max_enc}u",
       "typedef struct {PlzGlyph glyph; const char *packed;} PlzJpRow;",
       "static const PlzJpRow plz_jp_rows[] = {"]
for start in range(0,len(rows),CHUNK):
    name=f"jp_{start//CHUNK:02d}.inc"
    chunk=["/* Generated OFL bitmap glyph data; see licenses/PLAZA-JP-OFL.txt. */"]
    for i,(cp,n,x,y,w,h,adv,enc) in enumerate(rows[start:start+CHUNK],start):
        chunk.append(f' {{{{{cp},{i},{n},{x},{y},{w},{h},{adv},{EM}}},"{enc}"}},')
    (out/name).write_text("\n".join(chunk)+"\n")
    lines.append(f'#include "{name}"')
lines+=["};",""]
head.write_text("\n".join(lines))
print("JIS",len(jis)-len(missing),"missing",sorted(missing),"glyphs",len(rows),"max packed64",max_enc,"source bytes",sum(p.stat().st_size for p in out.glob("*.inc")))
