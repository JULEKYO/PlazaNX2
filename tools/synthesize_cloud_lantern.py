#!/usr/bin/env python3
"""Cloud Lantern — original slow, airy electronic ambience for Plaza-NX2.

Independent score and synthesis. No reference track, samples or recordings.
The score intentionally avoids repetitive melodic hooks. Circular overlap-add
preserves the tails across the loop; a brief edge ramp suppresses clicks.
"""
from pathlib import Path
import argparse, math, subprocess, tempfile, wave
import numpy as np

RATE=48000
DURATION=32
N=RATE*DURATION
TAU=2*np.pi

def hz(note):
    return 440*2**((note-69)/12)

def render():
    mix=np.zeros((N,2),dtype=np.float64)
    def event(start, samples, pan, gain):
        indices=(round(start*RATE)+np.arange(len(samples)))%N
        angle=(pan+1)*np.pi/4
        mix[indices,0]+=gain*np.cos(angle)*samples
        mix[indices,1]+=gain*np.sin(angle)*samples

    # Eight independently chosen open sonorities, no reference melody.
    blocks=[
        (0.0, 40, (55,62,66)),
        (4.0, 43, (57,62,67)),
        (8.0, 47, (54,61,64)),
        (12.0, 45, (57,64,71)),
        (16.0, 42, (54,60,67)),
        (20.0, 38, (55,62,69)),
        (24.0, 41, (53,60,66)),
        (28.0, 43, (55,59,64)),
    ]
    for j,(start,bass,notes) in enumerate(blocks):
        dur=5.8
        t=np.arange(round(dur*RATE))/RATE
        env=np.sin(np.clip(t/1.35,0,1)*np.pi/2)**2*np.sin(np.clip((dur-t)/1.8,0,1)*np.pi/2)**2
        for i,note in enumerate(notes):
            f=hz(note);phase=(.71*j+1.29*i)%TAU
            # Airy detuned partials drift slowly rather than a rhythmic groove.
            carrier=.7*np.sin(TAU*f*t+phase)+.2*np.sin(TAU*f*1.0018*t+phase+1.7)
            harmonic=.12*np.sin(TAU*f*2*t+phase+.3)+.035*np.sin(TAU*f*3*t-1.1)
            swell=.87+.13*np.sin(TAU*(.17+.03*i)*t+phase)
            event(start-.8+i*.18,(carrier+harmonic)*env*swell,(-.7,0,.7)[i],.047)
        event(start-.65,(np.sin(TAU*hz(bass)*t)+.07*np.sin(TAU*2*hz(bass)*t))*env,0,.048)

    # Infrequent, irregularly spaced bell-like particles, each a soft decay.
    particles=[(.9,75,-.42),(3.8,80,.65),(7.2,76,.18),(9.9,82,-.6),
               (13.7,78,.4),(15.1,74,-.1),(19.6,79,-.67),(23.4,71,.52),
               (25.8,77,-.45),(30.0,83,.33)]
    for start,note,pan in particles:
        t=np.arange(round(2.6*RATE))/RATE;f=hz(note)
        a=(1-np.exp(-t/.085))*np.sin(np.clip((2.6-t)/.35,0,1)*np.pi/2)**2
        y=np.sin(TAU*f*t)*np.exp(-t/1.05)+.12*np.sin(TAU*2.71*f*t+.4)*np.exp(-t/.28)+.07*np.sin(TAU*1.501*f*t-1.4)*np.exp(-t/.56)
        event(start,a*y,pan,.05)
    dry=mix.copy()
    for seconds,gain in ((.23,.10),(.38,.075),(.52,.05),(.79,.035)):
        mix+=gain*np.roll(dry[:,::-1],round(seconds*RATE),axis=0)
    # Tiny raised-cosine declick, not an audible long fade.
    ramp=np.sin(np.linspace(0,np.pi/2,round(.008*RATE)))**2
    mix[:len(ramp)]*=ramp[:,None];mix[-len(ramp):]*=ramp[::-1,None]
    mix*=min(10**(-23/20)/np.sqrt(np.mean(mix*mix)),.50/np.max(np.abs(mix)))
    return np.round(mix*32767).astype('<i2')

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('out',type=Path)
    args=parser.parse_args();args.out.parent.mkdir(parents=True,exist_ok=True)
    signal=render()
    with tempfile.TemporaryDirectory() as tmp:
        wav=Path(tmp)/'cloud-lantern.wav'
        with wave.open(str(wav),'wb') as f:
            f.setnchannels(2);f.setsampwidth(2);f.setframerate(RATE);f.writeframes(signal.tobytes())
        if args.out.suffix.lower()=='.wav':args.out.write_bytes(wav.read_bytes())
        else:
            subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(wav),
                '-map_metadata','-1','-c:a','libmp3lame','-b:a','96k',
                '-metadata','title=Cloud Lantern','-metadata','artist=Plaza-NX2 Original',str(args.out)],check=True)
    db=lambda x:20*math.log10(x/32768)
    print(f'{len(signal)} frames / 32 s; PCM RMS {db(np.sqrt(np.mean(signal.astype(float)**2))):.2f} dBFS, peak {db(np.max(np.abs(signal.astype(float)))):.2f} dBFS')

if __name__=='__main__':main()
