"""Read the shared PlayerClips.inl timeline, retaining the original strip prefix."""
from pathlib import Path
import re

source = Path(__file__).resolve().parents[1]/'Source/Priston/PlayerClips.inl'
clips = {}
frames = 0
for line in source.read_text().splitlines():
    if line and not line.startswith('//'):
        name,start,end = re.fullmatch(r'PLAYER_CLIP\((\w+), (\d+), (\d+)\)',line).groups()
        assert name not in clips and int(start)==frames and int(end)>frames, line
        clips[name] = int(end)-frames
        frames = int(end)+1
assert list(clips.items())[:4]==[('Idle',120),('Walk',24),('Run',19),('Cast',21)]
assert list(clips)[-1]=='Recover'
