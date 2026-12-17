"""Read the C++ timing contract from Blender and Unreal Python."""
from pathlib import Path
import re
local=Path(__file__).resolve().parent
header=local/'DenLayout.h'
if not header.exists(): header=local.parent/'Source/Priston/DenLayout.h'
text=header.read_text()
clips={key:(int(begin),int(length)) for key,begin,length in re.findall(r'FTake (\w+)\{(\d+),(\d+)\}',text)}
profiles={}
for name,values,anchor in re.findall(r'\{TEXT\("(\w+)"\),([0-9.f,]+),TEXT\("(\w+)"\)',text):
    profiles[name]=(*[float(v.strip('f')) for v in values.split(',')],anchor)
contact=int(re.search(r'int Impact=(\d+)',text)[1])
end=sum(1+n for start,n in clips.values())-1
assert len(profiles)==10 and end==sum(clips['Fall'])
assert all(i+n+1==j for (i,n),(j,m) in zip(clips.values(),list(clips.values())[1:]))
