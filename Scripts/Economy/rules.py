"""Shared catalogue. Compiler and export are local tools, never cooked."""
import bisect
import json
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def compile_rules():
    with tempfile.TemporaryDirectory() as directory:
        binary = Path(directory) / 'catalogue'
        subprocess.run([os.getenv('CXX', 'c++'), '-std=c++17', '-Wall', '-Werror',
                        str(HERE / 'export.cpp'), '-o', str(binary)], check=True)
        return json.loads(subprocess.check_output([str(binary)]))


R = compile_rules()
LEVELS = R['levels']
THRESHOLDS = [row['before'] for row in LEVELS[1:]]
LIMIT = 2**53-1  # exact even on the JSON/UE double boundary
SITES = [s for route in R['routes'] for s in route['sites']]
SITES += [[9,7900,5600], [11,49900,9200], [11,46200,32300],
          [12,21900,31100], [12,18000,28200]] + R['packs'] + [[10,46600,16500]]
TOWN, BELL = -1, -2
PACKS = range(71, 74)
DROPS = [''] + [b['drop'] for b in R['species'][1:]] + ['Sweetleaf', 'Silver rush']
BAG = [g[0] for g in R['goods']] + DROPS[1:]


class Refused(ValueError):
    pass


def require(condition, message):
    if not condition:
        raise Refused(message)


def checked(n, cap=LIMIT):
    require(type(n) is int and 0 <= n <= cap, 'amount outside limits')
    return n


def level(xp):
    return bisect.bisect_right(THRESHOLDS, checked(xp))


def fee(gross, carry=0, routing=0, bps=R['FeeBps'], share=R['TreasuryPct']):
    # Carry is a seller's fractional liability. Gross >= 2 keeps net positive.
    require(2 <= checked(gross) <= 1000000, 'price must be 2 to 1000000')
    cut, carry = divmod(gross*checked(bps, 5000)+checked(carry, 9999), 10000)
    treasury, routing = divmod(cut*checked(share, 100)+checked(routing, 99), 100)
    return gross-cut, treasury, cut-treasury, carry, routing


def award(rank, lvl, count):
    return max(1, R['ranks'][rank]['xp']*R['bonus'][count]*R['credit'][abs(lvl-rank)]//(count*10000))


def installed():
    available = {11,12}
    for i, row in enumerate(R['species'][1:], 1):
        stem = row['name'].replace(' ', '')
        base = ROOT / 'Content/Vale' / ('BellThief' if i == 10 else 'Monsters')
        pairs = [[base / (prefix+stem+'.uasset') for prefix in ('SK_', 'A_')]]
        if i == 1:
            pairs.append([base.parent / 'Knave' / f for f in ('SK_Knave.uasset','A_KnaveMotion.uasset')])
        if any(all(p.is_file() and p.stat().st_size > 256 for p in pair) for pair in pairs):
            available.add(i)
    return available


def brew(belt):
    """Indices of bound doses. The larger tray requires a worn leather belt."""
    return (0,1,2,0,1,2) if belt else (0,2)


if __name__ == '__main__':
    print(json.dumps(R, indent=2))
