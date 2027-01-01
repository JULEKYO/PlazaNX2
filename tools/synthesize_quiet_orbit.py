#!/usr/bin/env python3
"""Quiet Orbit — original dashboard ambience, entirely procedural synthesis.
No sample input. NumPy generates the score as PCM; FFmpeg encodes Opus.
"""
from pathlib import Path
import argparse, math, subprocess, tempfile, wave
import numpy as np

RATE=48000
BEAT=5/6 # 72 BPM, 12 bars / 40 seconds
DURATION=40
N=RATE*DURATION
TAU=2*np.pi

def hz(midi): return 440*2**((midi-69)/12)

def render():
    mix=np.zeros((N,2),dtype=np.float64)
    def event(start, samples, pan, gain):
        # Circular overlap-add so the score wraps with tails intact.
        indices=(round(start*RATE)+np.arange(len(samples)))%N
        angle=(pan+1)*np.pi/4
        mix[indices,0]+=gain*np.cos(angle)*samples
        mix[indices,1]+=gain*np.sin(angle)*samples
    # Deliberately original, softly shifting voicings; no external reference.
    chords=[
        (45, (57,60,64,69)), (43,(55,59,64,67)), (41,(57,60,64,67)),
        (48,(55,59,62,69)), (50,(57,60,65,69)), (45,(55,59,64,72)),
        (44,(56,60,63,67)), (43,(55,59,62,69)), (40,(55,60,64,71)),
        (41,(57,60,64,67)), (50,(57,62,65,69)), (45,(55,60,64,71))]
    # Warm sine / damped overtone bed with staggered circular envelopes.
    for bar,(bass,voicing) in enumerate(chords):
        start=bar*4*BEAT
        dur=4*BEAT+1.4
        t=np.arange(round(dur*RATE))/RATE
        a=np.clip(t/1.05,0,1); d=np.clip((dur-t)/1.35,0,1)
        env=np.sin(a*np.pi/2)**2*np.sin(d*np.pi/2)**2
        for i,note in enumerate(voicing):
            f=hz(note); ph=(bar*1.713+i*0.813)%TAU
            vib=.035*np.sin(TAU*(.19+i*.034)*t+ph)
            tone=(np.sin(TAU*f*t+ph+vib)+.24*np.sin(TAU*2*f*t+.4+ph)
                  +.07*np.sin(TAU*3*f*t+1.9+ph))
            breath=.9+.1*np.sin(TAU*.21*t+ph)
            event(start-.55+i*.055, tone*env*breath, (-.58,-.18,.18,.58)[i],.047)
        t=np.arange(round((4*BEAT+.65)*RATE))/RATE
        env=np.sin(np.clip(t/.6,0,1)*np.pi/2)**2*np.sin(np.clip((4*BEAT+.65-t)/.8,0,1)*np.pi/2)**2
        f=hz(bass)
        event(start-.30,(np.sin(TAU*f*t)+.18*np.sin(TAU*2*f*t))*env,0,.065)
    # Sparse hand-composed glass droplets, lightly inharmonic and understated.
    # No recurring hook; accents migrate around the stereo field.
    notes=[
        (1.5,76,-.28),(3.25,79,.30),(6.75,74,.15),(10.0,72,-.38),
        (11.5,76,.22),(14.0,81,.32),(18.0,77,-.32),(19.75,79,.18),
        (22.5,72,-.12),(25.0,75,.38),(28.75,74,-.35),(30.0,79,.20),
        (34.5,76,.18),(36.0,71,-.25),(39.0,77,.36),(43.5,74,-.22),
        (46.0,72,.25)]
    for beat,note,pan in notes:
        f=hz(note); t=np.arange(RATE*3)/RATE
        attack=1-np.exp(-t/.037); release=np.sin(np.clip((3-t)/.30,0,1)*np.pi/2)**2
        tone=attack*release*(np.sin(TAU*f*t)*np.exp(-t/0.8)+.20*np.sin(TAU*2.013*f*t)*np.exp(-t/.35)+.06*np.sin(TAU*3.06*f*t)*np.exp(-t/.19))
        event(beat*BEAT,tone,pan,.063)
    # Diffuse short circular stereo echoes, no impulse-response samples.
    dry=mix.copy()
    for seconds,gain in ((.173,.12),(.257,.085),(.419,.045),(.673,.024)):
        delay=round(seconds*RATE)
        mix+=gain*np.roll(dry[:,::-1],delay,axis=0)
    # Mathematically controlled seam: tiny raised-cosine declick, not a long fade.
    # The score/tails already cross the wrap; this only suppresses codec edge clicks.
    ramp=np.sin(np.linspace(0,np.pi/2,round(.008*RATE)))**2
    mix[:len(ramp)]*=ramp[:,None]; mix[-len(ramp):]*=ramp[::-1,None]
    rms=np.sqrt(np.mean(mix*mix))
    mix*=min(10**(-23/20)/rms, .50/np.max(np.abs(mix)))
    return np.round(mix*32767).astype('<i2')

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('out',type=Path)
    args=parser.parse_args()
    args.out.parent.mkdir(parents=True,exist_ok=True)
    signal=render()
    with tempfile.TemporaryDirectory() as tmp:
        wav=Path(tmp)/'quiet-orbit.wav'
        with wave.open(str(wav),'wb') as f:
            f.setnchannels(2); f.setsampwidth(2); f.setframerate(RATE); f.writeframes(signal.tobytes())
        if args.out.suffix.lower()=='.wav':
            args.out.write_bytes(wav.read_bytes())
        else:
            subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(wav),
                '-map_metadata','-1','-c:a','libopus','-b:a','64k','-vbr','on','-application','audio',
                '-serial_offset','170147','-metadata','title=Quiet Orbit','-metadata','artist=Plaza-NX2 Original',
                str(args.out)],check=True)
    def db(x): return 20*math.log10(x/32768)
    print(f'{len(signal)} frames / 40 s, PCM RMS {db(np.sqrt(np.mean(signal.astype(float)**2))):.2f} dBFS, peak {db(np.max(np.abs(signal.astype(float)))):.2f} dBFS')
if __name__=='__main__': main()
