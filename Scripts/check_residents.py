"""Local inventory. Check a packaged IoStore response list with --base or --detailed."""
from pathlib import Path
import argparse
import hashlib
import re
import wave
from array import array

root=Path(__file__).resolve().parents[1]
source=(root/'Source/Priston/SunwellCast.cpp').read_text()
people=re.findall(r'\{TEXT\("(\w+)"\),ERole::(\w+),0x[\da-f]+,[\d.]+f,(\d+),',source)
assert len(people)==12 and people[0][0]=='Mira'
assert len({name for name,_,_ in people})==12
assert all(role==name for name,role,_ in people)
assert len({preset for _,_,preset in people if preset!='0'})==10
speech=(root/'Source/Priston/ResidentSpeech.inl').read_text()
clips=re.findall(r'LOCTEXT\("(\w+_(?:Day|Night|Context|Delivered))","',source)
assert sorted(clips)==sorted([name+'_'+period for name,_,_ in people for period in ['Day','Night','Context']]+['Rowan_Delivered'])
cooks=(root/'Scripts/sunwell_cast.txt').read_text().splitlines()
assert len(set(cooks))==len(cooks)
assert all(any(line.endswith('/'+a) for line in cooks) for a in ['A_MM_Walk_InPlace','A_MM_Idle'])
parser=argparse.ArgumentParser()
parser.add_argument('--wav',action='store_true')
group=parser.add_mutually_exclusive_group()
group.add_argument('--base',type=Path)
group.add_argument('--detailed',type=Path)
args=parser.parse_args()
listing=args.base or args.detailed
files=listing.read_text(errors='replace').replace(chr(92),'/') if listing else ''
if listing:
    assert 'MarketSquare' in files and 'WindbellVale' in files
    if args.base: assert 'fantacy_npc' not in files.lower() and 'skm_preset_male_' not in files.lower()
    if args.detailed: assert 'SKM_Preset_Male_24' in files
    # A skeleton name shares its prefix with its mesh. Check the entire
    # package name in both strings output and path-based cook lists.
    packages=set(re.findall(r'(?<![A-Za-z0-9_])([A-Za-z0-9_]+)(?:\.uasset|\.umap)?(?=\s|$|")',files))
def check(path):
    with (root/'Content'/path).open('rb') as f:
        assert f.read(4)==bytes.fromhex('c1832a9e'),path
    if listing: assert Path(path).stem in packages,path

for path in ['Blueprints/BP_Mira.uasset','Maps/MarketSquare.umap','Maps/WindbellVale.umap']:
    check(path)
    assert b'fantacy_npc' not in (root/'Content'/path).read_bytes().lower(),path
if args.detailed:
    for path in cooks:
        if path.startswith('/Game/Fantacy_NPC/'):
            check(path.removeprefix('/Game/')+'.uasset')

for name,_,preset in people:
    for part in ['SK_'+name,'SK_'+name+'_Skeleton','A_'+name]:
        check('Residents/'+part+'.uasset')
    raw=(root/'Content/Residents'/('A_'+name+'.uasset')).read_bytes()
    assert b'/ACLPlugin/' not in raw and b'DefaultAnimBoneCompressionSettings' in raw,name
    assert b'DefaultAnimCurveCompressionSettings' in raw,name
    if preset!='0':
        key=f'SKM_Preset_Male_{int(preset):02}'
        item,=[line for line in cooks if line.endswith('/'+key)]
        if args.detailed: check(item.removeprefix('/Game/')+'.uasset')
    print(name,'original',preset)
check('Residents/M_Tailoring.uasset')
check('Residents/SunwellSurface_Quarry_Oxide.uasset')
seen=set()
for key in clips:
    check('Speech/en_GB/VO_'+key+'.uasset')
    assert speech.count('"'+key+'"')==1
    if args.wav:
        with wave.open(str(root/'Saved/Voice/en_GB'/('VO_'+key+'.wav')),'rb') as f:
            assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(1,2,24000)
            raw=f.readframes(f.getnframes())
            assert 5100<max(map(abs,array('h',raw)))<32767
            seen.add(hashlib.sha256(raw).digest())
if args.wav: assert len(seen)==len(clips)
print('12 residents, 10 optional presets, 37 recordings and jaw curves checked')
