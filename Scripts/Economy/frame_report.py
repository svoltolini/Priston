"""Read UE CSVProfiler idle windows after removing the first 100 startup frames."""
import csv
from pathlib import Path
import statistics
import sys


def measure(path):
    with path.open(encoding='utf-8-sig') as source:
        records=csv.reader(source)
        col=next(records).index('FrameTime')
        ms=[]
        for row in records:
            if len(row)<=col or row[col]=='FrameTime':
                break
            ms.append(float(row[col]))
        sample=ms[100:350]
        if len(sample)!=250:
            raise ValueError(f'{path} has {len(ms)} frames')
        return f'{statistics.median(sample):.2f} / {sorted(sample)[237]:.2f} ms'


if __name__=='__main__':
    for path in sorted(Path(sys.argv[1]).glob('*/Saved/Profiling/CSV/*.csv')):
        print(path.parts[-5],measure(path))
