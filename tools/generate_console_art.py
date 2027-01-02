#!/usr/bin/env python3
"""Crop the approved original console-family generated atlas; immutable RGBA runtime assets."""
from PIL import Image,ImageDraw
from pathlib import Path
import sys
src=Image.open(sys.argv[1]).convert('RGBA')
assert src.size==(1262,1246)
dest=Path(sys.argv[2]);dest.mkdir(parents=True,exist_ok=True)
xs=[0,318,633,950,1262];ys=[0,344,650,963,1246]
names=['nes','snes','n64','gamecube','wii','ds','3ds','gb','gbc','gba','ps1','ps2','psp','genesis','atari','library']
name_index=[(name,i) for i,name in enumerate(names)]
sheet=Image.new('RGB',(8*150,4*150));draw=ImageDraw.Draw(sheet)
for n,(name,i) in enumerate(name_index):
 tile=src.crop((xs[i%4],ys[i//4],xs[i%4+1],ys[i//4+1]))
 alpha=tile.getchannel('A'); bbox=alpha.point(lambda x:255 if x>40 else 0).getbbox()
 assert bbox and bbox[0]>0 and bbox[1]>0 and bbox[2]<tile.width and bbox[3]<tile.height
 # Include some true translucent edge and remove invisible low-alpha field.
 x,y,X,Y=bbox;tile=tile.crop((max(0,x-3),max(0,y-3),min(tile.width,X+3),min(tile.height,Y+3)))
 tile.putalpha(tile.getchannel('A').point(lambda a:0 if a<7 else a))
 tile.thumbnail((86,86),Image.Resampling.LANCZOS)
 out=Image.new('RGBA',(96,96));out.paste(tile,((96-tile.width)//2,(96-tile.height)//2))
 # Propagate nearby RGB into fully transparent edge pixels to make straight
 # alpha interpolation fringe-free. Alpha remains exactly unchanged.
 p=out.load()
 for _ in range(2):
  old=out.copy().load()
  for yy in range(96):
   for xx in range(96):
    r,g,b,a=old[xx,yy]
    if a or (r or g or b):continue
    for nx,ny in ((xx-1,yy),(xx+1,yy),(xx,yy-1),(xx,yy+1)):
     if 0<=nx<96 and 0<=ny<96:
      rr,gg,bb,aa=old[nx,ny]
      if aa or rr or gg or bb:p[xx,yy]=(rr,gg,bb,0);break
 raw=out.tobytes();assert len(raw)==96*96*4
 with (dest/f'{name}.inc').open('w') as f:
  f.write('/* Original Plaza-generated 96x96 RGBA asset, immutable. */\nstatic const uint8_t plz_console_'+name+'[]={\n')
  for start in range(0,len(raw),24):f.write(','.join(str(v) for v in raw[start:start+24])+',\n')
  f.write('};\n')
 for dark in range(2):
  x=(n%8)*150;y=(n//8+dark*2)*150
  bg=Image.new('RGBA',(150,150),'#202631' if dark else 'white')
  big=out.resize((126,126),Image.Resampling.LANCZOS);bg.alpha_composite(big,(12,5));sheet.paste(bg.convert('RGB'),(x,y));draw.text((x+10,y+132),name,fill='white' if dark else 'black')
sheet.save(sys.argv[3])
