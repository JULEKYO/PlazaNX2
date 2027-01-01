#!/usr/bin/env python3
"""Build a compact alpha-mask font from DejaVu Sans (Bitstream Vera notice included)."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import sys
FONT_SIZE=48
font=ImageFont.truetype(sys.argv[1],FONT_SIZE)
out=Path(sys.argv[2])
chars=sorted(set(range(32,127))|{ord(x) for x in "ąćęłńóśźżĄĆĘŁŃÓŚŹŻ•–—…’‘“”"})
records=[]; blob=[]
for cp in chars:
    ch=chr(cp)
    x0,y0,x1,y1=font.getbbox(ch,anchor="ls")
    w,h=x1-x0,y1-y0
    advance=round(font.getlength(ch)*64)
    assert w<=64 and h<=64 and 0<=advance<65536
    image=Image.new("L",(w,h),0)
    if w and h:
        ImageDraw.Draw(image).text((-x0,-y0),ch,font=font,fill=255,anchor="ls")
    alpha=[(x+8)//17 for x in image.getdata()]
    off=len(blob)
    i=0
    while i<len(alpha):
        a=alpha[i];n=1
        while i+n<len(alpha) and alpha[i+n]==a and n<16:n+=1
        blob.append(a*16+n-1);i+=n
    records.append((cp,off,len(blob)-off,x0,y0,w,h,advance,FONT_SIZE))
assert len(blob)<65536
ascent,descent=font.getmetrics()
lines=["/* Generated Plaza Sans glyph masks from the licensed DejaVu Sans.",
       " * See licenses/DEJAVU-FONT.txt; no proprietary console art or font. */",
       "#define PLZ_FONT_SIZE %d"%FONT_SIZE,"#define PLZ_FONT_ASCENT %d"%ascent,
       "#define PLZ_FONT_DESCENT %d"%descent,
       "typedef struct {uint32_t cp;uint16_t offset,length;int8_t x,y;uint8_t w,h;uint16_t advance64;uint8_t em;} PlzGlyph;",
       "static const PlzGlyph plz_glyphs[] = {"]
for row in records:lines.append(" {"+",".join(str(x) for x in row)+"},")
lines += ["};","static const uint8_t plz_font_data[] = {"]
for i in range(0,len(blob),24):lines.append(" "+",".join(str(x) for x in blob[i:i+24])+",")
lines+=["};",""]
out.write_text("\n".join(lines))
print("glyphs",len(records),"RLE bytes",len(blob),"output",out.stat().st_size)
