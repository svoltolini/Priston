#!/usr/bin/env python3
"""Recompute per-run results from archived Development walks without pooling percentiles."""
import argparse
import csv
import json
import math
from pathlib import Path
import re
from statistics import mean
from performance import metrics, rival

FIELD = ['EastBell','BellRoad','PearRows','Brook','Ridge','Canopy','PearCross']
FIGHTS = ['Field','Solo','Three','Five','Starfall','Wyrm','Boundary']
ROOM = ['Bank','Library','SunBell']
PAGES = ['World','Title','Pause','Options','Help','Quit','Chart','Display','Bag','Guide']

WEATHER = ['Afternoon','Rain','Clearing','Sunset','Night','Dawn','Noon']
SEASONS = ['Spring','Summer','Autumn','Winter','SnowStart','SnowBuilding','Snow','SnowDusk',
           'SnowNight','AfterSnow','Settling','WinterRest','Thaw']
ERRAND = ['Stall','Lift','Carry','Meet','Offer','Return','Settle']
CIRCUITS = ['PearRows','CloverFold','HazelRise','ReedBend','Bellscar','BellRoad','NorthBridge',
            'MiddleBridge','SouthBridge']

def segment(row, name):
    stage,phase,world,scene,page=(int(row[k]) for k in ['stage','phase','world','scene','page'])
    if int(row['travel']): return 'depart-town' if world==1 else 'depart-field'
    if 100<=phase<100+len(WEATHER): return 'weather-'+WEATHER[phase-100]
    if 200<=phase<200+len(SEASONS): return 'season-'+SEASONS[phase-200]
    if 300<=phase<300+len(ERRAND): return 'pear-'+ERRAND[phase-300]
    if name in ('atlas','journey'): return 'menu-'+PAGES[page]+f'-{stage}'
    if name=='ClassWalk': return 'class-'+row['look']+'-'+str(stage)
    if world==2:
        if row.get('pan_finish'): return 'pan-finish'
        if name.startswith('circuit') and stage>=300:
            return 'position' if stage==300 else CIRCUITS[int(name[-1])]
        if name.startswith('study') or name in ('PlayerNear','PlayerMobility','PlayerInterrupt'):
            return 'player-'+row['look']+'-'+str(stage)
        if stage>=1000:
            return ('warm-' if stage%2==0 else 'pan-')+FIELD[(stage-1000)//2]
        if 0<=scene<len(FIGHTS): return 'fight-'+FIGHTS[scene]
        if 60<=stage<96: return f'monster-{1+(stage-60)//4}-'+['setup','idle','combat','reward'][stage%4]
        return {0:'bell-arrival',1:'bell-ready',2:'pear-approach',3:'pear-aim',4:'solo',
                5:'reward',6:'herb-start',7:'gather',8:'guide',9:'guide-close',40:'bell-reset',
                41:'bell-approach',42:'bell-return',44:'pack-reset',45:'scout',46:'wake',47:'fight',
                48:'escape',49:'clearing'}.get(stage,f'vale-{stage}')
    if world==1:
        if name in ('road','soak','east','wet','fight','monster','stars','den','valeAudio','MonsterWalk','BellThiefWalk',
                    'PlayerNear','PlayerInterrupt','PlayerMobility') or name.startswith(('look','study','circuit','pearTravel')):
            return 'town-to-cart' if stage==1 else 'town-arrival'
        if stage==0 and name in ('rooms','exits','outside','inn','repeat','profile') and 0<phase<18:
            part=ROOM[phase//6]
            action=['transfer','approach','entry','aisle','hold','exit'][phase%6]
            if action=='exit' and int(row.get('room',0)): return part+'-hold'
            if action=='entry' and int(row.get('room',0))==0 and (name not in ('outside','inn') or (name=='inn' and part=='SunBell')): return part+'-approach'
            return part+'-'+action
        if 1<=stage<=6: return 'market'
        if stage==0: return 'settle' if phase else 'startup'
        if stage in (7,8): return 'mira'
        if stage in (25,26): return 'quay-civic'
        if stage in (49,50,51): return 'mill'
        if stage in (16,18): return 'pier'
        if stage in (38,39): return 'residents-approach'
        if stage in (40,41): return 'residents-portrait'
        if 100<=stage<130: return 'trade-'+str(stage)
        if 130<=stage<150: return 'hud-'+str(stage)
        if 70<=stage<100: return 'waylight-'+str(stage)
        return {29:'college',150:'pear-delivery',160:'lane',161:'lane-return',162:'orchard',163:'orchard-return'}.get(stage,f'town-{stage}')
    return 'init'

def partition(frames, name):
    for i in range(1,len(frames)):
        if frames[i-1]['world']!=frames[i]['world']:
            key='load-Vale' if int(frames[i]['world'])==2 else 'load-Sunwell'
            j=i
            while j>0 and int(frames[j-1]['travel']): j-=1
            yield key,sum(1 for k in range(1,i+1) if frames[k]['world']==frames[i]['world'] and
                          frames[k-1]['world']!=frames[k]['world']),frames[j:i+1]
    start=0
    serial={}
    while start<len(frames):
        key=segment(frames[start],name)
        stop=start+1
        while stop<len(frames) and segment(frames[stop],name)==key: stop+=1
        block=frames[start:stop]
        serial[key]=serial.get(key,0)+1
        yield key,serial[key],block
        # The engine interval ending at the first observation of the new map
        # contains OpenLevel. Keep the full visit and also show what followed.
        if start and frames[start-1]['world']!=block[0]['world']:
            yield key+'-after-load',serial[key],block[1:]
        if key.startswith('fight-'):
            warm=float(block[0]['time'])
            yield key+'-steady',serial[key],[x for x in block if float(x['time'])-warm>=.6]
        if key=='market':
            yield 'market-opening',serial[key],[x for x in block if int(x['stage']) in (1,2)]
        if key.endswith('-exit'):
            yield key+'-event',serial[key],block[:1]
            first=float(block[0]['time'])
            after=[x for x in block[1:] if float(x['time'])-first<=4]
            yield key+'-following',serial[key],after
            if len(block)>1+len(after):
                # Record the whole interval that straddles the end of the
                # window separately. It can stall for all four seconds.
                yield key+'-crossing',serial[key],[block[1+len(after)]]
            for i in range(4):
                yield key+f'-s{i+1}',serial[key],[x for x in after if i<float(x['time'])-first<=i+1]
        start=stop

def check_pans(frames,log):
    starts=[int(v) for v in re.findall(r'PerfSite \w+ frame=(\d+)',log)]
    if len(starts)!=len(FIELD): return False
    # Some builds leave the final stage set on the separate request-exit
    # frame. Preserve that interval, outside the 96+240 scheduled frames.
    if (frames and int(frames[-1]['frame'])==starts[-1]+336 and
        'PristonTour PASS' in log and 'Vale landscape' in log):
        frames[-1]['pan_finish']=True
    for i,start in enumerate(starts):
        for warm in (True,False):
            stage=1000+2*i+int(not warm)
            actual=[int(x['frame']) for x in frames if int(x['stage'])==stage and not x.get('pan_finish')]
            expected=range(start,start+96) if warm else range(start+96,start+336)
            if actual!=list(expected): return False
    return True

def presentation(states, pids):
    """Compare sampled windows and focus to this invocation's actual process IDs."""
    observed = [state for state in states if 'front_game=' in state]
    def count(key):
        return sum(bool(pids.intersection(map(int,re.findall(key+r'=(\d+)',state)))) for state in observed)
    return len(observed), count('visible_game'), count('front_game')

def inspect_run(folder):
    info=json.loads((folder/'run.json').read_text())
    log=(folder/'log').read_text(errors='replace') if (folder/'log').exists() else ''
    flags=info['command']
    route=info['route']
    issues=[]
    if info.get('copied_profile'): issues.append('functional save copy')
    if info.get('code',1) or not re.search(r'(?:PristonTour|AtlasCheck) PASS '+info['size']+r'\b',log):
        issues.append('no verified pass')
    raw_views=re.findall(r'PerfView frame=(\d+) target=(\d+x\d+) viewport=(\d+x\d+) scene=(\d+x\d+)',log)
    # A reflection capture on a map switch can precede the main viewport in the same frame.
    views=list({frame:(target,viewport,scene) for frame,target,viewport,scene in raw_views}.values())
    quality=next((x.split('=')[1] for x in flags if x.startswith('-GraphicsPreset=')),'High')
    scale={'Low':.55,'Medium':.77,'High':1.}[quality]
    def matches(t,v,s):
        if t!=info['size'] or v!=t: return False
        if route=='GraphicsWalk': return True
        if scale==1: return s==v
        return all(abs(int(a)*scale-int(b))<=8 for a,b in zip(v.split('x'),s.split('x')))
    if not views or not all(matches(*v) for v in views):
        issues.append('check view')
    profiles={'Low':'55 shadows=0 reflections=0 effects=1','Medium':'77 shadows=1 reflections=1 effects=2',
              'High':'100 shadows=3 reflections=3 effects=3'}
    required=profiles if route=='GraphicsWalk' else [quality]
    if not all(f'Priston graphics {p} scale={profiles[p]}' in log for p in required):
        issues.append('check preset')
    if route=='GraphicsWalk':
        width,height=map(int,info['size'].split('x'))
        for fraction in (.55,.77,1.):
            if not any(all(abs(a*fraction-b)<=2 for a,b in zip((width,height),map(int,s.split('x'))))
                       for _,_,s in views):
                issues.append('missing scale')
                break
    lower={flag.lower() for flag in flags}
    if lower.intersection(('-usefixedtimestep','screenshots','-marketshots','-deterministicaudio')):
        issues.append('functional')
    if any(x.startswith(('-countstreet','-csv','-trace','-execcmds','-monsterbench','-playerbench','-atlasstats','-audiotrace','-fxsurvey','-fps=','-benchmark','-nullrhi','-dpcvars=','-ini:')) for x in lower):
        issues.append('diagnostic')
    rivals=set()
    game_pids=set()
    seen=0
    samples=folder/'load.jsonl'
    if samples.exists():
        for line in samples.read_text().splitlines():
            _,tasks=json.loads(line)
            for task in tasks:
                if task[4]:
                    seen+=1
                    game_pids.add(task[0])
                elif rival(task): rivals.add(task[3])
    if not seen: issues.append('unknown load')
    if rivals: issues.append('overlap '+','.join(sorted(rivals)))
    power=[info['start'],info.get('end','')]
    power_path=folder/'power.jsonl'
    if power_path.exists():
        power.extend(json.loads(line)[1] for line in power_path.read_text().splitlines())
    probes,visible,foreground=presentation(power[2:],game_pids)
    if info['display'] and probes:
        if visible!=probes or any('asleep=1' in state for state in power[2:]): issues.append('check window')
        if foreground!=probes: issues.append('check focus')
    if any(re.search(r'thermal=[1-9]|low_power=1',state) for state in power): issues.append('check thermal/power')
    if any('AC Power' not in state for state in power): issues.append('power')
    if re.search(r'Log.*(?:Error:|Fatal error:)|PristonTour FAIL|AtlasCheck FAIL',log): issues.append('check errors')
    audio='off' if '-NoSound' in flags else 'offline' if '-DeterministicAudio' in flags else 'device'
    devices=set(re.findall(r'PerfMap .*audioDevice=(\d)',log))
    if audio=='device' and ('0' in devices or not re.search(r'(Starting AudioMixer|Audio Device.*initialized|Starting Audio Buffer)',log,re.I)):
        issues.append('check audio')
    if audio=='off' and ('1' in devices or 'all audio being disabled' not in log):
        issues.append('check silence')
    mix=re.findall(r'MIX_STATS .*?dropped=(\d+) stolen=(\d+).*?max_us=(\d+)',log)
    if audio=='device' and any(int(drop)>0 for drop,_,_ in mix): issues.append('audio drops')
    if route not in ('atlas','journey') and '-PristonTour' not in log: issues.append('check tour')
    data=folder/'capture/PristonFrames.csv'
    frames=[]
    if data.is_file():
        with data.open() as f: frames=list(csv.DictReader(f))
    if not frames: issues.append('missing samples')
    if route=='repeat' and sum(x['phase']=='17' and y['phase']!='17' for x,y in zip(frames,frames[1:]))!=5:
        issues.append('incomplete room loops')
    if '-RecreateStreet' in flags and 'PerfStreetMode recreate=1' not in log: issues.append('control unavailable')
    if any(int(x['hud'])==0 for x in frames if x['world']!='0'):
        # These tour drivers deliberately switch to a cinematic view. Keep
        # them in the functional results, outside the HUD-on budget screen.
        cinematic=(route in ('LakeWalk','PortalWalk','BellThiefWalk','PlayerNear') or
                   route.startswith('study') or 'screenshots' in flags)
        issues.append('cinematic HUD' if cinematic else 'check HUD')
    if frames and route not in ('GraphicsWalk','atlas','journey') and any(
            int(x['preset'])!=list(profiles).index(quality) for x in frames if x['world']!='0'):
        issues.append('preset changed')
    if frames and all(int(x['look'])<0 for x in frames): issues.append('no local look')
    if '-FXStarChecks' in flags:
        # This one-tick check returns before the timed encounter reel runs.
        if 'Starfall lock, cooldown, contact, loss at 30 and 60' not in log:
            issues.append('incomplete star check')
        if 'functional' not in issues: issues.append('functional')
    elif route in ('fight','monster'):
        if not any(int(x['stars'])==5 and x['scene']=='4' for x in frames): issues.append('five stars missing')
        if not all(any(x['scene']==str(i) and int(x['pack'])==n for x in frames)
                   for i,n in ((2,3),(3,5),(4,5))): issues.append('pack mismatch')
    if route in ('east','wet') and not check_pans(frames,log):
        issues.append('incomplete pan')
    if route in ('exits','outside','inn','rooms','profile','repeat') and any(not any(int(x['phase'])==i for x in frames) for i in (5,11,17)):
        issues.append('incomplete exits')
    if route.startswith('circuit') and f'Vale circuit={route[-1]} legs=' not in log: issues.append('incomplete circuit')
    if route=='soak' and ('PerfTrip 5 ' not in log or len(re.findall('Load map complete /Game/Maps/WindbellVale',log))<5):
        issues.append('incomplete soak')
    if route in ('road','soak','pearTravel') and not any(x['world']=='2' for x in frames): issues.append('no Vale')
    if route in ('LaneWalk','OrchardWalk') and 'district stage=' not in log: issues.append('missing district')
    if route.startswith('look') and not any(x['look']==route[-1] and x['world']=='2' for x in frames): issues.append('wrong look')
    if any(int(b['frame'])!=int(a['frame'])+1 for a,b in zip(frames,frames[1:])): issues.append('frame gap')
    loads=re.findall(r'Took ([\d.]+) seconds to LoadMap\(/Game/Maps/([^)]+)',log)
    pso=re.findall(r'Encountered (\d+) PSO creation hitches',log)
    nav=re.findall(r'PerfNav world=(\d+) frame=(\d+) time=([\d.]+)',log)
    summary=dict(nav_ready_s=' '.join(f'{world}@{ts}' for world,_,ts in nav),
                 display_samples=probes,visible_samples=visible,foreground_samples=foreground,
                 recreate='-RecreateStreet' in flags,loads=' '.join(f'{name}={seconds}' for seconds,name in loads),
                 pso_lower_bound=int(pso[-1]) if pso else '',run=folder.parent.name+'/'+folder.name, route=route, quality=quality, size=info['size'],
                 display=info['display'],audio=audio,views=' '.join('/'.join(v) for v in views),status='; '.join(issues) or 'review',
                 first_frame_s=frames[0]['time'] if frames else '',elapsed_s=round(info.get('duration',0),2),
                 samples=len(frames),sha=info['sha256'][:12],
                 seed='random' if route in ('atlas','journey') else next(
                     (x.split('=')[1] for x in flags if x.startswith('-ValeSeed=')),'default'),
                 vsync=' '.join(sorted(set(re.findall(r'PerfMap .*vsync=(-?\d+)',log)))),
                 maxfps=' '.join(sorted(set(re.findall(r'PerfMap .*maxfps=([\d.]+)',log)))),
                 audio_max_us=max((int(maximum) for _,_,maximum in mix),default=''),
                 audio_dropped=sum(int(drop) for drop,_,_ in mix) if mix else '',
                 audio_stolen=sum(int(stolen) for _,stolen,_ in mix) if mix else '',
                 resident_rigs=len(set(re.findall(r'Sunwell rig (\w+) SKM?_',log))),
                 resident_presets=len(set(re.findall(r'Sunwell rig (\w+) SKM_',log))))
    changes={int(b['frame']) for a,b in zip(frames,frames[1:]) if a['world']!=b['world']}
    rows=[]
    for label,occ,group in partition(frames,route):
        if not group: continue
        values=[float(r['ms']) for r in group]
        worst=group[values.index(max(values))]
        row=dict(**summary,segment=label,visit=occ,first=group[0]['frame'],last=group[-1]['frame'],
                 worst_frame=worst['frame'],**metrics(values))
        row['transition']=('-exit' in label or label.endswith('-entry') or label.startswith(('depart-','load-'))
                           or any(int(row['first'])<=frame<=int(row['last']) for frame in changes))
        row['exit_frames_4s']=''
        if label.endswith('-exit'):
            row['exit_frames_4s']=sum(float(x['time'])-float(group[0]['time'])<=4 for x in group[1:])
        row['budget']='' if row['transition'] or row['n']<30 or summary['status']!='review' else (
            'met' if row['fps']>=60 and row['p95']<=16.67 else 'miss')
        for col in ['game','render','rhi']:
            measurements=[float(x[col]) for x in group]
            row[col]=round(mean(measurements),3) if any(measurements) else 'unavailable'
        row.update(max_used_mib=round(max(int(x['used']) for x in group)/2**20,1),
                   end_used_mib=round(int(group[-1]['used'])/2**20,1),peak_mib=round(int(group[-1]['peak'])/2**20,1),
                   gc_events=len({x['gc'] for x in group if int(x['gc'])>=int(group[0]['frame'])}),
                   pack=max(int(x['pack']) for x in group),stars=max(int(x['stars']) for x in group),
                   hud=min(int(x['hud']) for x in group),look=group[0]['look'],hour=group[0]['hour'],
                   start_x=group[0]['x'],start_y=group[0]['y'],yaw=group[0]['yaw'])
        rows.append(row)
    return summary,rows

def write(path,rows):
    with path.open('w',newline='') as f:
        if not rows: return
        writer=csv.DictWriter(f,fieldnames=rows[0])
        writer.writeheader()
        writer.writerows(rows)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    args=p.parse_args()
    return int(not report(args.root))

def passes(runs,segments,checks):
    ok=True
    for run in runs:
        for name in checks:
            results=[r for r in segments if r['run']==run['run'] and r['segment']==name]
            if (run['size']!='2560x1440' or run['quality']!='High' or run['status']!='review'
                or not results or any(r['budget']!='met' for r in results)):
                print('No qualifying pass',run['run'],name)
                ok=False
    return bool(runs) and ok

def report(root,checks=()):
    runs,segments=[],[]
    for meta in sorted(root.rglob('run.json')):
        if not (meta.parent/'load.jsonl').exists(): continue
        summary,rows=inspect_run(meta.parent)
        runs.append(summary)
        segments.extend(rows)
        print(summary['run'],summary['status'],summary['samples'])
    write(root/'runs.csv',runs)
    write(root/'segments.csv',segments)
    return passes(runs,segments,checks) and all(r['samples'] and not re.search(
        r'no verified|control unavailable|check view|check preset|missing scale|preset changed|incomplete|wrong look|'
        r'pack mismatch|stars missing|missing district|no Vale|frame gap|check HUD|check audio|check silence|check tour',
        r['status']) for r in runs)

if __name__=='__main__':
    raise SystemExit(main())
