#!/usr/bin/env python3
"""Build standalone PlazaNX2 V4 theme profiles from public palettes.
Original geometric artwork, no commercial game assets or fonts included.
Requires Pillow and numpy. Run with the desired output directory argument.
"""
import math, sys, zipfile, shutil
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageColor

THEMES = {
    # bg, panel, accent, secondary, text, illustration
    'Catppuccin Mocha': ('#1e1e2e','#313244','#cba6f7','#94e2d5','#cdd6f4','orbits'),
    'Catppuccin Latte': ('#eff1f5','#ccd0da','#8839ef','#179299','#4c4f69','ribbons'),
    'Dracula': ('#282a36','#44475a','#bd93f9','#ff79c6','#f8f8f2','moon'),
    'Nord': ('#2e3440','#3b4252','#88c0d0','#81a1c1','#eceff4','mountains'),
    'Tokyo Night': ('#1a1b26','#292e42','#7aa2f7','#bb9af7','#c0caf5','city'),
    'Rose Pine': ('#191724','#26233a','#ebbcba','#9ccfd8','#e0def4','hills'),
}
def rgb(hex): return ImageColor.getrgb(hex)
def mix(a,b,t): return tuple(round(x+(y-x)*t) for x,y in zip(a,b))
def bg_theme(t):
    base,panel,acc,sec,fg=map(rgb,t[:5]); mode=t[5]; w,h=1920,1080
    # Subtle radial lighting and a quiet centre for icons.
    yy,xx=np.mgrid[0:h,0:w]; radial=np.maximum(0,1-np.sqrt(((xx-w*.77)/(w*.96))**2+((yy-h*.14)/(h*.8))**2))
    t=(.10+.64*radial+.20*yy/h).clip(0,1)
    arr=np.array(base)[None,None,:]*(1-t[...,None])+np.array(panel)[None,None,:]*t[...,None]
    im=Image.fromarray(np.uint8(np.round(arr)), 'RGB').convert('RGBA')
    # Draw smooth, low-opacity artwork at double size and downsample.
    S=2; lay=Image.new('RGBA',(w*S,h*S)); d=ImageDraw.Draw(lay)
    def line(points,color,width=2):d.line([(int(x*S),int(y*S)) for x,y in points],fill=color,width=max(1,int(width*S)),joint='curve')
    def poly(points,color):d.polygon([(int(x*S),int(y*S)) for x,y in points],fill=color)
    def ellipse(box,color=None,outline=None,width=1):d.ellipse(tuple(int(x*S) for x in box),fill=color,outline=outline,width=max(1,int(width*S)))
    if mode=='orbits':
        for k,r in enumerate([190,290,400,530,680]):
            ellipse((1510-r,-60-r,1510+r,-60+r),None,(*acc,35+5*k),2.1)
        for k,r in enumerate([120,230,340]):
            ellipse((-70-r,930-r,-70+r,930+r),None,(*sec,42),2)
        ellipse((1570,70,1730,230),(*acc,25));ellipse((1640,180,1670,210),(*sec,130))
    elif mode=='ribbons':
        for i,col in enumerate([acc,sec,acc]):
            y=870+i*55; pts=[(x,y+90*math.sin(x/370+i*.6)) for x in range(-20,1950,5)]
            poly(pts+[(1950,1200),(-20,1200)],(*col,23));line(pts,(*col,70),2)
        ellipse((1550,-270,2120,300),None,(*acc,72),3)
    elif mode=='moon':
        ellipse((1480,20,1755,295),(*acc,70));ellipse((1550,-15,1810,245),(*base,255))
        poly([(0,1080),(0,920),(250,805),(400,960),(670,840),(900,970),(1100,810),(1340,970),(1570,805),(1920,920),(1920,1080)],(*sec,29))
        for x,y in [(80,90),(242,142),(1390,170),(1700,420),(1820,210),(1230,76),(920,165)]: 
            line([(x-5,y),(x+5,y)],(*sec,160),1.5);line([(x,y-5),(x,y+5)],(*sec,160),1.5)
    elif mode=='mountains':
        for pts,c in [([(0,1080),(0,900),(230,680),(420,840),(735,555),(1025,820),(1375,490),(1700,810),(1920,630),(1920,1080)],(*sec,55)), ([(0,1080),(0,945),(270,800),(545,1000),(950,770),(1210,980),(1580,735),(1920,925),(1920,1080)],(*acc,55))]:poly(pts,c)
        for i in range(5):
            pts=[(x,130+i*19+34*math.sin(x/260+i*.4)) for x in range(-10,1940,5)];line(pts,(*acc,25),2)
        ellipse((1520,75,1650,205),(*acc,70))
    elif mode=='city':
        ellipse((1420,40,1640,260),(*sec,56))
        for i in range(25):
            x=i*82-20; top=830+(i*79)%155; color=(*acc,28 if i%2 else 42)
            poly([(x,1080),(x,top),(x+55,top),(x+55,1080)],color)
            for y in range(top+20,1040,28):
                if (i+y)%3==0:poly([(x+10,y),(x+16,y),(x+16,y+11),(x+10,y+11)],(*sec,90))
        for i in range(1,9):line([(0,1080-i*12),(1920,1080-i*12)],(*sec,18),1)
    else:
        for i,col in enumerate([acc,sec,acc]):
            pts=[(x,890+i*75+100*math.sin(x/290+i*1.1)) for x in range(-20,1950,5)]
            poly(pts+[(1950,1200),(-20,1200)],(*col,28));line(pts,(*col,85),2)
        for i in range(4):ellipse((1500-50*i,40-50*i,1660+50*i,200+50*i),None,(*acc,42),2)
    im.alpha_composite(lay.resize((w,h),Image.Resampling.LANCZOS))
    return im.convert('RGB')
def tile(t,selected):
    base,panel,acc,sec,fg=map(rgb,t[:5]); S=2;n=512;im=Image.new('RGBA',(n*S,n*S));d=ImageDraw.Draw(im)
    # Interior panel with quiet transparency; preserve existing game art.
    d.rounded_rectangle((14,14,1010,1010),radius=102,fill=(*panel,232 if selected else 185),outline=(*acc,255 if selected else 110),width=10 if selected else 5)
    d.rounded_rectangle((27,27,997,997),radius=88,outline=(*fg,43),width=3)
    if selected:d.rounded_rectangle((420,961,604,977),radius=8,fill=(*acc,255))
    return im.resize((n,n),Image.Resampling.LANCZOS)
def folder(t):
    base,panel,acc,sec,fg=map(rgb,t[:5]);S=2;im=Image.new('RGBA',(1024,1024));d=ImageDraw.Draw(im)
    # Two softly edged planes, no text; visible at small icon sizes.
    d.rounded_rectangle((112,240,912,790),radius=78,fill=(*mix(base,acc,.62),255))
    d.rounded_rectangle((112,183,452,380),radius=70,fill=(*mix(base,acc,.62),255))
    d.rounded_rectangle((112,309,912,818),radius=77,fill=(*acc,255),outline=(*fg,165),width=6)
    d.rounded_rectangle((168,369,858,421),radius=25,fill=(*fg,95))
    d.rounded_rectangle((420,554,604,586),radius=14,fill=(*mix(base,sec,.4),175))
    return im.resize((512,512),Image.Resampling.LANCZOS)
def main(dest):
    dest=Path(dest); root=dest/'config'/'plazanx2'/'themes';root.mkdir(parents=True,exist_ok=True)
    for name,t in THEMES.items():
        p=root/name;p.mkdir(exist_ok=True)
        bg_theme(t).save(p/'background.jpg',quality=92,optimize=True,progressive=False,subsampling=0)
        tile(t,False).save(p/'tile.png',optimize=True)
        tile(t,True).save(p/'selected.png',optimize=True)
        folder(t).save(p/'folder.png',optimize=True)
    print('Generated:',len(THEMES),'profiles;',sum(1 for _ in root.glob('*/*')),'images')
if __name__=='__main__':main(sys.argv[1] if len(sys.argv)>1 else 'out')
