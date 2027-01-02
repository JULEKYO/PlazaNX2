#!/usr/bin/env python3
"""Arrange actual test PPM readbacks, never generate substitute artwork."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import sys
prefix=sys.argv[1] if len(sys.argv)>1 else '/tmp/plz-interp'
D=Path(__file__).resolve().parents[1]/'docs'
fonts=Path('/usr/share/fonts/truetype/dejavu')
font=ImageFont.truetype(str(fonts/'DejaVuSans.ttf'),20)
bold=ImageFont.truetype(str(fonts/'DejaVuSans-Bold.ttf'),26)
small=ImageFont.truetype(str(fonts/'DejaVuSans.ttf'),17)
W,H,pad=630,354,18
labels=('Endpoint A','Endpoint B','True halfway reference','Simple blend','Motion-compensated','Fallback mask (red = original A)')
names=('endpoint-A','endpoint-B','reference','blend','compensated','fallback-mask')
out=Image.new('RGB',(3*W+4*pad,2*(2*(H+34)+82)+40),(19,25,36));draw=ImageDraw.Draw(out)
for section,(scene,title,stats) in enumerate((('clean','Known integer translation (no occluder)','Blend MAE 5.90074/255 | compensated 0.00000 (exact) | no fallback'),('occluded','Known motion with stationary occluder','Blend MAE 4.88275/255 | compensated 0.29731 | 15,264 fallback pixels'))):
    y0=section*(2*(H+34)+82)+14
    draw.text((pad,y0),title,font=bold,fill=(238,244,251));draw.text((pad,y0+35),stats,font=small,fill=(167,203,225))
    for i,(name,label) in enumerate(zip(names,labels)):
        x=pad+(i%3)*(W+pad);y=y0+72+(i//3)*(H+34)
        img=Image.open(f'{prefix}-{scene}-{name}.ppm').convert('RGB')
        assert img.size==(1280,720)
        out.paste(img.resize((W,H),Image.Resampling.NEAREST),(x,y))
        draw.text((x+4,y+H+4),label,font=font,fill=(231,236,243))
        if name in ('reference','compensated','fallback-mask'):
            img.save(D/f'{scene}-{name}.png',optimize=True)
draw.text((pad,out.height-30),'Actual Mesa GLES3 synthetic framebuffer readbacks; arranged and reduced for comparison. Not game footage or device GPU timing.',font=small,fill=(167,203,225))
out.save(D/'frame-interpolation-contact-sheet.png',optimize=True)
