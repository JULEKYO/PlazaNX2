#!/usr/bin/env python3
"""Render the clean rewrite's actual C drawing commands using host Pillow.
This is source-rendered preview, not a Unity or Switch2 screenshot."""
from pathlib import Path
import math, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont
ROOT=Path(__file__).resolve().parents[1]
OUT=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'preview'
OUT.mkdir(parents=True,exist_ok=True)
S=2
fontroot=Path('/usr/share/fonts/truetype/dejavu')
families=['DejaVuSans.ttf','DejaVuSansMono.ttf','DejaVuSans.ttf','DejaVuSans.ttf','DejaVuSans.ttf','DejaVuSans.ttf']
names=['Wii-Channels','Nintendo-DS','Nintendo-3DS','Wii-U-Plaza','Nintendo-Switch','Nintendo-Switch-2']
def rgb(x):return '#'+x
def draw(txt,style):
    im=Image.new('RGB',(1280*S,720*S),'#151b26');d=ImageDraw.Draw(im);text_boxes=[]
    for line in txt.splitlines():
      typ,*parts=line.split(' ')
      if typ=='R':
        x,y,w,h,r=map(int,parts[:5]); c=rgb(parts[5])
        box=(x*S,y*S,(x+w)*S-1,(y+h)*S-1)
        if r:d.rounded_rectangle(box,radius=min(r*S,w*S//2,h*S//2),fill=c)
        else:d.rectangle(box,fill=c)
      elif typ=='T':
        x,y,w,h,px=map(int,parts[:5]); c=rgb(parts[5]);a=int(parts[6]);label=' '.join(parts[7:])
        if not label:continue
        family=families[style]
        if px>=30 and family=='DejaVuSans.ttf':family='DejaVuSans-Bold.ttf'
        font=ImageFont.truetype(str(fontroot/family),max(px*S,10))
        while d.textlength(label,font=font)>w*S-8 and len(label)>2:
          label=label[:-2].rstrip()+'…'
        if d.textlength(label,font=font)>w*S-8:continue
        if a==0:pos=(x*S+4,(y+h/2)*S);anchor='lm'
        elif a==1:pos=((x+w/2)*S,(y+h/2)*S);anchor='mm'
        else:pos=((x+w)*S-4,(y+h/2)*S);anchor='rm'
        # Ellipsize and fit actual font metrics; never place glyphs outside its assigned box.
        box=d.textbbox(pos,label,font=font,anchor=anchor)
        while box[3]-box[1]>h*S-2 and font.size>10:
          font=ImageFont.truetype(str(fontroot/family),font.size-1);box=d.textbbox(pos,label,font=font,anchor=anchor)
        # Font ascender/descender can be asymmetric around anchor. Correct actual glyph bounds.
        shift_x=max(0,x*S-box[0])-max(0,box[2]-(x+w)*S)
        shift_y=max(0,y*S-box[1])-max(0,box[3]-(y+h)*S)
        pos=(pos[0]+shift_x,pos[1]+shift_y);box=d.textbbox(pos,label,font=font,anchor=anchor)
        if box[0]<x*S or box[1]<y*S or box[2]>(x+w)*S or box[3]>(y+h)*S:
          raise AssertionError(f'font overflow: style {style} {label!r} {box} / {(x*S,y*S,(x+w)*S,(y+h)*S)}')
        if box[2]>box[0] and box[3]>box[1]:
          for prev,prev_label in text_boxes:
            if min(box[2],prev[2])>max(box[0],prev[0]) and min(box[3],prev[3])>max(box[1],prev[1]):
              raise AssertionError(f'text overlap: style {style} {label!r} with {prev_label!r}')
          text_boxes.append((box,label))
        d.text(pos,label,font=font,fill=c,anchor=anchor)
    return im.resize((1280,720),Image.Resampling.LANCZOS)
with tempfile.TemporaryDirectory() as td:
  exe=Path(td)/'preview'
  subprocess.run(['cc','-std=c11','-pedantic','-Wall','-Wextra','-Werror','-I'+str(ROOT/'src/ui'),str(ROOT/'src/ui/menu_view.c'),str(ROOT/'src/ui/appearance.c'),str(ROOT/'tools/preview_menu.c'),'-o',str(exe)],check=True)
  imgs=[]
  for i,name in enumerate(names):
    im=draw(subprocess.check_output([str(exe),str(i)],text=True),i);im.save(OUT/(name+'.png'));imgs.append(im)
    # Stress actual selected title and tile text without storing additional pictures.
    draw(subprocess.check_output([str(exe),str(i),'long'],text=True),i)
    draw(subprocess.check_output([str(exe),str(i),'folder-panel'],text=True),i)
  custom=draw(subprocess.check_output([str(exe),'5','custom'],text=True),5);custom.save(OUT/'Custom-Colors.png')
  editor=draw(subprocess.check_output([str(exe),'5','editor'],text=True),5);editor.save(OUT/'Color-Editor.png')
  layout=draw(subprocess.check_output([str(exe),'5','layout'],text=True),5);layout.save(OUT/'Custom-Layout.png')
  draw(subprocess.check_output([str(exe),'5','layout-long'],text=True),5)
  sheet=Image.new('RGB',(1400,1312),'#151b26');d=ImageDraw.Draw(sheet);f=ImageFont.truetype(str(fontroot/'DejaVuSans-Bold.ttf'),26)
  d.text((25,14),'PLAZA-NX2  /  Six clean rewrite styles',font=f,fill='white')
  sf=ImageFont.truetype(str(fontroot/'DejaVuSans.ttf'),15);d.text((26,49),'Source-rendered host previews • sample icons • not Switch 2 hardware screenshots',font=sf,fill='#aab9cc')
  for i,(name,im) in enumerate(zip(names,imgs)):
    x=20+(i%2)*700;y=78+(i//2)*410
    d.text((x+3,y),name.replace('-',' '),font=f,fill='white')
    sheet.paste(im.resize((660,371),Image.Resampling.LANCZOS),(x,y+35))
  sheet.save(OUT/'Six-Menu-Styles.png')
  print('PASS: six previews, six long-name stress scenes, custom palette, editor and custom layout stress; glyph bounds and zero text-box overlaps')
