#!/usr/bin/env python3
"""Join the UE CSV Profiler to controller segments using in-band frame markers."""
import argparse
from collections import Counter
import csv
import math
from pathlib import Path
import re
from statistics import mean
from performance_report import write

METRICS = ['FrameTime','GameThreadTime','RenderThreadTime','RHIThreadTime','GPUTime',
           'GameThreadTime_CriticalPath','RenderThreadTime_CriticalPath','GPU/Basepass',
           'GPU/ShadowDepths','GPU/RenderVelocities','GPU/Prepass','GPU/VisibilityCommands',
           'GPU/BeginOcclusionTests','GPU/SSAO','GPU/Lights','GPU/ScreenSpaceReflections',
           'GPU/Translucency','GPU/TAA','GPU/SlateUI','GPU/SubmitBufferUploads',
           'RHI/DrawCalls','RHI/PrimitivesDrawn','DrawCall/Basepass','DrawCall/ShadowDepths']

def join(device,segments):
    with device.open(errors='replace') as f:
        rows=csv.reader(f)
        header=next(rows)
        if not header or header[0]!='EVENTS': raise ValueError('Missing CSV Profiler header')
        markers=[]
        data=[]
        for i,row in enumerate(rows):
            if not row or row[0].startswith('['): break
            if row[0]=='EVENTS':
                # UE appends columns as new scopes run and writes the complete
                # header after the last sample. Existing indices must be stable.
                if row[:len(header)]!=header: raise ValueError('Reordered CSV columns')
                header=row
                break
            for label in re.findall(r'(?:Priston|Door)_[^;\s]*?_F(\d+)',row[0]):
                markers.append((i,int(label)))
            data.append(row)
    columns=METRICS + sorted(set(key for key in header if key.startswith('Priston/')))
    use={key:header.index(key) for key in columns if header.count(key)==1}
    if len(markers)<2: raise ValueError('No paired frame markers in capture')
    offsets=Counter(frame-i for i,frame in markers)
    if len(offsets)!=1: raise ValueError(f'Inconsistent marker offsets: {offsets}')
    delta=next(iter(offsets))
    result=[]
    for row in segments:
        start=int(row['first'])-delta
        stop=int(row['last'])-delta+1
        if start<0 or stop>len(data): continue
        out={k:row[k] for k in ('run','segment','visit','first','last','n')}
        out.update(offset=delta,anchors=len(markers))
        for key in columns:
            values=[]
            if key in use:
                try: values=[float(r[use[key]]) for r in data[start:stop]]
                except (IndexError,ValueError): values=[]
            if len(values)!=int(row['n']) or not all(math.isfinite(x) for x in values) or not any(values):
                out[key]='unavailable'
            else: out[key]=round(mean(values),4)
        result.append(out)
    return result

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path,help='one experiment folder containing segments.csv')
    args=p.parse_args()
    with (args.root/'segments.csv').open() as f: segments=list(csv.DictReader(f))
    results=[]
    for device in args.root.glob('*/capture/Profiling/CSV/**/*.csv'):
        folder=device.relative_to(args.root).parts[0]
        relevant=[row for row in segments if row['run'].split('/')[-1]==folder]
        if relevant:
            results.extend(join(device,relevant))
    if not results: raise ValueError('No complete segments in device CSV')
    keys=list(dict.fromkeys(k for row in results for k in row))
    write(args.root/'passes.csv',[{k:row.get(k,'unavailable') for k in keys} for row in results])

if __name__=='__main__':
    main()
