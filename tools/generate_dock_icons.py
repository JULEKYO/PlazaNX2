#!/usr/bin/env python3
"""Rasterize pinned Lucide ISC SVGs to compact alpha masks for the native UI."""
from pathlib import Path
import tempfile,subprocess
from PIL import Image
root=Path(__file__).resolve().parents[1]
names=["library-big","folder","palette","music","settings","gamepad-2","heart","sliders-horizontal","search","folder-plus","accessibility","eye-off","eye","refresh-cw","arrow-down-a-z","filter","hard-drive","arrow-left","arrow-right","circle-help","log-out","folder-open","circle-play","star","layout-grid","gamepad","circle-x"]
data=[];starts=[]
with tempfile.TemporaryDirectory() as tmp:
    for name in names:
        out=Path(tmp)/f"{name}.png"
        subprocess.run(["inkscape",str(root/"third_party/lucide/icons"/f"{name}.svg"),"--export-background-opacity=0","--export-width=64","--export-height=64",f"--export-filename={out}"],check=True,capture_output=True)
        a=list(Image.open(out).convert("RGBA").getchannel("A").getdata())
        assert len(a)==4096 and max(a)==255
        q=[(x+8)//17 for x in a];starts.append(len(data));i=0
        while i<len(q):
            n=1
            while n<16 and i+n<len(q) and q[i+n]==q[i]: n+=1
            data.append(q[i]*16+n-1);i+=n
starts.append(len(data))
out=root/"src/ui/dock_icons.inc"
out.write_text("/* Generated Lucide 0.468.0 (ISC), see third_party/lucide/LICENSE. */\nstatic const unsigned plz_dock_offsets[]={"+",".join(map(str,starts))+"};\nstatic const unsigned char plz_dock_alpha[]={\n"+"\n".join(",".join(str(v) for v in data[i:i+24])+"," for i in range(0,len(data),24))+"\n};\n")
print(out,len(data))
