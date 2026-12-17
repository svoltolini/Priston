#!/usr/bin/env python3
"""Measure Priston stereo submix captures and offline takes. Requires NumPy and FFmpeg."""
import argparse
import json
import math
from pathlib import Path
import re
import subprocess

import numpy as np


def audio_params(file):
    if file.suffix == '.f32':
        return 'f32le', '<f4', 48000, 1.
    if file.suffix == '.pcm':
        return 's16le', '<i2', 24000, 32768.
    raise ValueError(f"Unknown audio format {file}")


def log_db(x):
    return round(20 * math.log10(max(1e-10, x)), 3)


def inspect(file, ffmpeg):
    fmt, dtype, rate, scale = audio_params(file)
    source = np.memmap(file, dtype=dtype, mode='r').reshape(-1, 2)
    power = np.zeros(3)
    peak = jump = near = silence = longest = bad = 0
    previous = source[0].astype(float) / scale
    for start in range(0, len(source), rate):
        block = source[start:start + rate].astype(float) / scale
        bad += np.count_nonzero(~np.isfinite(block))
        if bad:
            raise ValueError(f'{file} has nonfinite samples')
        square = (block * block).sum(axis=0)
        power[:2] += square
        power[2] += (block.mean(axis=1) ** 2).sum()
        peak = max(peak, np.abs(block).max())
        near += np.count_nonzero(np.abs(block) >= .99)
        jump = max(jump, np.abs(np.diff(block, axis=0, prepend=previous[None])).max())
        previous = block[-1]
        nonzero = np.flatnonzero(np.max(abs(block), axis=1) > .000001)
        if len(nonzero):
            longest = max(longest, silence + nonzero[0], (np.diff(nonzero).max(initial=1) - 1))
            silence = len(block) - 1 - nonzero[-1]
        else:
            silence += len(block)
        longest = max(silence, longest)
    result = subprocess.run([str(ffmpeg), '-nostdin', '-hide_banner', '-f', fmt, '-ar', str(rate),
                             '-ac', '2', '-i', str(file), '-af', 'ebur128=peak=true', '-f', 'null', '-'],
                            stderr=subprocess.PIPE, text=True, check=True)
    last = result.stderr.split('Summary:')[-1]
    loudness = re.search(r'I:\s+([-0-9.]+) LUFS', last)
    true_peak = re.search(r'Peak:\s+([-0-9.]+) dBFS', last)
    rms = np.sqrt(power / len(source))
    return dict(take=str(file), hz=rate, seconds=round(len(source)/rate, 3),
                sample_peak_dbfs=log_db(peak), near_ceiling_samples=int(near), non_finite=int(bad),
                max_jump=round(float(jump), 5), max_silence_ms=round(float(longest)*1000/rate, 3),
                rms_dbfs=[log_db(x) for x in rms],
                mono_change_db=log_db(rms[2] / max(1.e-10, math.sqrt(.5*(rms[0]**2+rms[1]**2)))),
                integrated_lufs=float(loudness[1]) if loudness else None,
                true_peak_dbtp=float(true_peak[1]) if true_peak else None,
                short_term_max_lufs=max((float(x) for x in re.findall(r' S:\s*([-0-9.]+)', result.stderr)),default=None))


def exercise(file):
    src = np.memmap(file, dtype='<f4', mode='r').reshape(-1, 2)
    text = (file.parent / 'log').read_text(errors='replace')
    results, checks, timing = {}, [], []
    for b, lv, frame, rate in re.findall(r'MIX_TEST bus=(\d+) level=(\d+) frame=(\d+) rate=(\d+)', text):
        frame, rate = int(frame), int(rate)
        chunk = src[frame:frame + int(rate * 1.16)]
        if not int(lv):
            chunk = chunk[int(.38 * rate):]
        rms = math.sqrt(np.mean(np.square(chunk, dtype=float)))
        results.setdefault(b, []).append(log_db(rms))
    checks.append(len(results) == 7)
    for key, levels in results.items():
        checks.append(len(levels) == 3 and levels[0] < -96 and levels[1] > -92 and levels[2] > -90)
        if key in ('0','3','4','5','6') and len(levels) == 3:
            checks.append(abs(levels[2] - levels[1] - 6.02) < 2.2)
    for side, frame, rate in re.findall(r'MIX_PLANT side=(-?\d+) frame=(\d+) rate=(\d+)', text):
        frame, rate = int(frame), int(rate)
        window = src[frame:frame + int(rate * .39)]
        onset = np.flatnonzero(np.max(np.abs(window), axis=1) > 0.0001)
        if not len(onset):
            checks.append(False)
            continue
        energy = np.sum(window**2,axis=0)
        timing.append(round(1000*float(onset[0])/rate, 3))
        checks.append(int(side)*(energy[1]-energy[0]) > 0)
    checks.append('MIX_EXERCISE PASS' in text and len(timing) == 12)
    return dict(test=file.parent.name, buses_db=results, onset_ms=timing, passed=bool(all(checks)))


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--ffmpeg', default='ffmpeg')
    ap.add_argument('files', type=Path, nargs='+')
    ap.add_argument('--exercise', action='store_true')
    args = ap.parse_args()
    failed = False
    for path in args.files:
        row = exercise(path) if args.exercise else inspect(path, args.ffmpeg)
        print(json.dumps(row, allow_nan=False), flush=True)
        if args.exercise:
            failed |= not row['passed']
        else:
            failed |= (row['near_ceiling_samples'] > 0 or min(row['rms_dbfs'][:2]) < -95 or
                       row['true_peak_dbtp'] is None or row['true_peak_dbtp'] > -1 or row['max_jump'] > .9)
    raise SystemExit(int(failed))
