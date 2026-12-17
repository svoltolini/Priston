"""Encode the optional development tour's fixed-step viewport and offline audio at 30 fps."""
import sys
import subprocess
import re
from pathlib import Path
import numpy as np
import soundfile as sf

args=sys.argv[1:]
with_replays=args[-1:] == ['--include-replay']
if with_replays: args.pop()
folder,ffmpeg,size,target=args
folder=Path(folder)
src=folder/'SunwellPeople.bgra'
bed=folder/'SunwellPeople.pcm'
log=(folder/'log').read_text()
num,expected=map(int,re.search(r'Resident film (\d+) frames requested (\d+)',log).groups())
w,h=map(int,size.split('x'))
assert num==expected and src.stat().st_size==num*w*h*4 and bed.stat().st_size==num*800*4
audio=np.fromfile(bed,dtype='<i2').reshape(-1,2).astype(float)*.50
cues=re.findall(r'Resident cue (\d+) (\w+)',log)+[(num,'cut')]
if with_replays:
    # The recorder emits changes of key. The interruption probe also presses
    # Hear again after one second while the same SoundWave is still playing.
    # Restore that restart at the matching simulation frame for this mix.
    assert '-InterruptRound' in log and 'resumed visits=5' in log
    expanded=[]
    count=0
    for (start,name),(end,_) in zip(cues,cues[1:]):
        expanded.append((start,name))
        if name.startswith(('VO_Rowan_', 'VO_Elsbet_')):
            assert int(start)+30<int(end)
            expanded.append((int(start)+30,name))
            count+=1
    assert count==5
    cues=expanded+[(num,'cut')]
for (start,name),(end,_) in zip(cues,cues[1:]):
    if name=='cut': continue
    wave,rate=sf.read(Path(__file__).resolve().parents[1]/'Saved/Voice/en_GB'/(name+'.wav'))
    assert rate==24000
    first=int(start)*800
    voice=wave[:int(end)*800-first]
    n=min(len(voice),720)
    voice[-n:]*=np.linspace(1,0,n)
    audio[first:first+len(voice)]*=.52
    audio[first:first+len(voice)]+=voice[:,None]*18200
assert np.max(np.abs(audio))<32767
mixed=folder/('replay.wav' if with_replays else 'mix.wav')
sf.write(mixed,audio/32768,24000)
subprocess.run([ffmpeg,'-y','-v','error','-f','rawvideo','-pix_fmt','bgra','-s',size,'-r','30',
                '-i',str(src),'-i',str(mixed),'-c:v','libx264','-threads','5','-preset','veryfast',
                '-crf','17','-pix_fmt','yuv420p','-c:a','aac','-b:a','160k','-movflags','+faststart',target],check=True)
