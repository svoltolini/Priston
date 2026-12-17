#!/usr/bin/env python3
"""Run serial packaged Mac walks in isolated profiles and report raw frame intervals."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import statistics
import subprocess
import time
import uuid

ROOT = Path(__file__).resolve().parents[1]
ROUTES = {
    'market': '-SunwellBench',
    'rooms': '-SunwellBench -RoomWalk -BankWalk',
    'exits': '-SunwellBench -RoomWalk -ExitStudy',
    'outside': '-SunwellBench -RoomWalk -ExitStudy -VisitMask=0',
    'inn': '-SunwellBench -RoomWalk -ExitStudy -VisitMask=4',
    'repeat': '-SunwellBench -RoomWalk -ExitStudy -RoomLoops=5 -CountStreet',
    'college': '-SunwellBench -CollegeWalk',
    'mill': '-SunwellBench -MillWalk -MarketHour=22 -MarketRain',
    'pear': '-MarketHour=17.69 -PearWalk',
    'snow': '-MarketHour=22 -MarketSnow',
    'road': '-ValeWalk -ValeRoad',
    'east': '-ValeWalk -FieldStudy -MarketHour=14',
    'wet': '-ValeWalk -FieldStudy -MarketHour=19 -MarketRain',
    'fight': '-ValeWalk -ValeReel -FightStudy -MarketHour=11',
    'monster': '-ValeWalk -ValeReel -MonsterBench -MarketHour=11',
    'stars': '-ValeWalk -FXStarChecks -MarketHour=11 -UseFixedTimeStep -FPS=30',
    'players': '-PlayerBench',
    'soak': '-ValeWalk -ReturnTrips=5',
    'profile': '-SunwellBench -RoomWalk -BankWalk -ExitStudy -csvCaptureFrames=30000 -csvGpuStats -csvCompression=0 -PerfEndMarketCSV',
    'block': '-PearWalk -MarketHour=17.69 -BlockRound -RepeatRound',
    'interrupt': '-PearWalk -MarketHour=17.69 -InterruptRound -MidnightRound',
    'pearTravel': '-ValeWalk -ValeRoad -PearTravel -MarketHour=17.25',
    'atlas': '-AtlasCheck',
    'journey': '-AtlasCheck -AtlasJourney',
    'audio': '-SoundCheck -DeterministicAudio',
    'valeAudio': '-SoundCheck -DeterministicAudio -ValeWalk -ValeRoad -PlayerAudio',
    'den': '-ValeWalk -ValeReel -DenChecks -UseFixedTimeStep -FPS=30',
    'tour': '',
}
for flag in ('GateWalk LaneWalk LakeWalk OrchardWalk PortalWalk MarketCycle SeasonCycle ClimateTravel '
             'ResidentsWalk PointerWalk ClassWalk HudWalk OutfitWalk WaylightWalk GraphicsWalk').split():
    ROUTES[flag] = '-' + flag
for flag in ('MonsterWalk', 'BellThiefWalk'):
    ROUTES[flag] = '-ValeWalk -' + flag
for rate in [30, 60, 120]:
    ROUTES['study'+str(rate)] = f'-ValeWalk -PlayerStudy -MarketHour=14 -UseFixedTimeStep -FPS={rate}'
for flag in ('PlayerNear', 'PlayerInterrupt', 'PlayerMobility'):
    ROUTES[flag] = '-ValeWalk -UseFixedTimeStep -FPS=30 -' + flag + (' -PlayerStudy' if flag=='PlayerNear' else '')
for i in range(9):
    ROUTES['circuit'+str(i)] = f'-ValeWalk -ValeCircuit={i}'
for i in range(7):
    ROUTES['look'+str(i)] = f'-ValeWalk -ValeRoad -ClassVale -TravelLook={i}'

def metrics(values):
    t = sorted(values)
    n = len(t)
    if not n or t[0] <= 0 or not all(map(math.isfinite,t)):
        raise ValueError('Missing or invalid frame intervals')
    result = dict(n=n, seconds=sum(t)/1000, fps=1000/statistics.mean(t),
                  **{f'p{p}': t[math.ceil(n*p/100)-1] for p in (50,95,99)}, worst=t[-1])
    for threshold in (16.67, 33.33, 50):
        count = sum(x > threshold for x in t)
        result[f'over{int(threshold)}'] = count
        result[f'percent{int(threshold)}'] = 100*count/n
    result['lost_ms'] = sum(max(0,x-16.67) for x in t)
    result['hitch_excess_ms'] = sum(x-16.67 for x in t if x>33.33)
    return {k:round(v,4) for k,v in result.items()}

def output(*args):
    return subprocess.run(args,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True).stdout

def status():
    probe=os.environ.get('PRISTON_HOST_PROBE')
    return output('pmset','-g','batt')+output('pmset','-g','therm')+(output(probe) if probe else '')

BUILDERS = {'UnrealEditor','UnrealEditor-Cmd','UnrealPak','ShaderCompileWorker',
            'clang','clang++','ld','dotnet','xcodebuild','Blender','blender','UnrealInsights'}

def rival(task):
    _,cpu,_,name,own=task
    return not own and (name=='Priston' or (name in BUILDERS and cpu>=20)
                        or (name not in ('WindowServer','kernel_task') and cpu>=100))

def sample(bundle):
    # Inspect executable names only. Avoid collecting command lines from unrelated apps.
    procs = []
    for row in output('ps','-axo','pid=,pcpu=,rss=,comm=').splitlines():
        fields = row.split(None,3)
        if len(fields)!=4: continue
        pid,cpu,rss,path = fields
        name = Path(path).name
        own = name=='Priston' and Path(path).resolve()==(bundle/'Contents/MacOS/Priston').resolve()
        if name=='Priston' or name in BUILDERS or float(cpu)>35:
            procs.append((int(pid),float(cpu),int(rss),name,own))
    return procs

def measure(dest, app, name, args, extra):
    dest.mkdir(parents=True,exist_ok=False)
    if args.wait_quiet:
        while True:
            busy=[x for x in sample(dest) if rival(x)]
            power=status()
            if not busy and 'AC Power' in power and not re.search(r'thermal=[1-9]|low_power=1',power): break
            with (dest/'waiting.jsonl').open('a') as f: print(json.dumps([time.time(),busy,power]),file=f)
            time.sleep(15)
    suffix = 'Perf'+uuid.uuid4().hex
    # The signed app is sandboxed. UE resolves Saved under its Mac container.
    profile = (Path.home()/'Library/Containers/io.github.svoltolini.Priston/Data/Library/Application Support/Epic/Priston'/('Saved_'+suffix))
    if profile.exists(): raise FileExistsError(profile)
    if args.copy_profile:
        # Only game data and preferences. Never point the process at its input.
        profile.mkdir(parents=True)
        for pattern in ('Config/Mac/GameUserSettings.ini','Settings/*.txt','SaveGames/*.sav'):
            for source in args.copy_profile.glob(pattern):
                target=profile/source.relative_to(args.copy_profile)
                target.parent.mkdir(parents=True,exist_ok=True)
                shutil.copyfile(source,target)
        if not list((profile/'SaveGames').glob('*.sav')):
            raise ValueError('No .sav files in the supplied profile')
    bundle = dest/'Builds/Mac/Priston.app'
    bundle.parent.mkdir(parents=True)
    # Keep one stable executable per variant to avoid treating every run as a new install.
    # The verified, sandboxed game uses its own isolated Saved directory per invocation.
    if not (app/'Contents/MacOS/Priston').is_file(): raise FileNotFoundError(app)
    bundle.symlink_to(app,target_is_directory=True)
    (dest/'Scripts').mkdir()
    shutil.copy2(ROOT/'Scripts/mac.sh',dest/'Scripts/mac.sh')
    flags = ROUTES[name].split()+extra
    for key,default in [('GraphicsPreset',args.quality),('MarketHour','15'),('ValeSeed',str(args.seed))]:
        if name=='atlas' or (name=='journey' and key=='GraphicsPreset'): continue
        if not any(s.startswith('-'+key+'=') for s in flags):
            flags.append(f'-{key}={default}')
    if args.trace:
        profile.mkdir(parents=True,exist_ok=True)
        flags.extend(['-trace=cpu,gpu,frame,bookmark,loadtime,task,file,stats,memtag',
                      '-tracefile='+str(profile/'game.utrace')])
    if args.csv_frames:
        flags.extend(['-csvCaptureFrames='+str(args.csv_frames),'-csvGpuStats','-csvCompression=0'])
    flags.extend(['-SavedDirSuffix='+suffix,'-PristonPerf'])
    if not args.display:
        flags.append('-RenderOffScreen')
        if '-DeterministicAudio' not in flags and not args.sound: flags.append('-NoSound')
    if name in ('atlas','journey'):
        subprocess.run(['codesign','--verify','--deep','--strict',str(bundle)],check=True)
        subprocess.run(['lipo','-verify_arch','arm64',str(bundle/'Contents/MacOS/Priston')],check=True)
        x,y=args.size.split('x')
        cmd=[str(bundle/'Contents/MacOS/Priston'),'-windowed','-ResX='+x,'-ResY='+y,'-ForceRes','-unattended','-stdout','-FullStdOutLogOutput']
        if args.shots: flags.append('-MarketShots')
        log=dest/'log'
    else:
        action='screenshots' if args.shots else 'tour'
        cmd=['./Scripts/mac.sh',action]
        log=dest/f'Saved/Logs/{action}.log'
    cmd.extend(flags)
    info = dict(route=name, command=cmd, size=args.size, display=args.display, app=str(app),
                copied_profile=bool(args.copy_profile), splash=args.display or name in ('atlas','journey'),
                start=status(), epoch=time.time(), sha256=hashlib.sha256((app/'Contents/MacOS/Priston').read_bytes()).hexdigest())
    json_path=dest/'run.json'
    json_path.write_text(json.dumps(info,indent=2))
    with (log if name in ('atlas','journey') else dest/'helper').open('w') as out, (dest/'load.jsonl').open('w') as monitor:
        next_check=time.time()+15
        child=subprocess.Popen(cmd,cwd=dest,stdout=out,stderr=subprocess.STDOUT,
                               env=dict(os.environ,PRISTON_TOUR_SIZE=args.size,
                                        PRISTON_TOUR_SPLASH='1' if args.display else '0'))
        while True:
            now=time.time()
            print(json.dumps([now,sample(bundle)]),file=monitor,flush=True)
            if now>=next_check:
                with (dest/'power.jsonl').open('a') as f: print(json.dumps([now,status()]),file=f)
                next_check=now+15
            try:
                child.wait(timeout=1)
                break
            except subprocess.TimeoutExpired: pass
    if profile.is_dir():
        subprocess.run(['cp','-cR',str(profile),str(dest/'capture')],check=True)
    info.update(profile=str(profile),code=child.returncode, end=status(), duration=time.time()-info['epoch'])
    if log.exists() and log!=dest/'log': shutil.copyfile(log,dest/'log')
    json_path.write_text(json.dumps(info,indent=2))
    if (dest/'log').exists():
        for line in (dest/'log').read_text(errors='replace').splitlines():
            if re.search(r'(PristonTour|AtlasCheck) (PASS|FAIL)|SunwellTime|PerfView',line):
                print(line[-200:],flush=True)
    print(dest,child.returncode,flush=True)
    return child.returncode

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('routes',nargs='+',choices=ROUTES)
    p.add_argument('--app',type=Path,default=ROOT/'Builds/Mac/Priston.app')
    p.add_argument('--candidate',type=Path,help='alternate with this bundle')
    p.add_argument('--compare-street',action='store_true',help='original visibility path A, normal B (same cook by default)')
    p.add_argument('--wait-quiet',action='store_true',help='wait for AC power and other games and build activity to clear')
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--check',action='append',default=[],metavar='SEGMENT',
                   help='require a clean 1440p High result within budget for this segment in each run')
    p.add_argument('--repeat',type=int,default=1)
    p.add_argument('--size',default='2560x1440')
    p.add_argument('--quality',choices=['Low','Medium','High'],default='High')
    p.add_argument('--seed',type=int,default=44)
    p.add_argument('--display',action='store_true',help='windowed with sound')
    p.add_argument('--copy-profile',type=Path,help='copy saves and preferences into a new isolated atlas session')
    p.add_argument('--sound',action='store_true',help='also enable sound offscreen')
    p.add_argument('--shots',action='store_true')
    p.add_argument('--trace',action='store_true',help='diagnostic Unreal Insights capture')
    p.add_argument('--csv-frames',type=int,help='diagnostic CSV Profiler capture length')
    p.add_argument('--flag',action='append',default=[])
    args=p.parse_args()
    if args.copy_profile and args.routes!=['atlas']: p.error('copy-profile requires atlas alone')
    if any(re.search(r'(?i)(?:^|\s)[-/](?:savedDirSuffix|userdir|projectSavedDir|abslog|log)=',flag)
           for flag in args.flag):
        p.error('profile and log locations are managed by the runner')
    if args.repeat<1: p.error('repeat must be positive')
    if not re.fullmatch(r'[1-9][0-9]{2,4}x[1-9][0-9]{2,4}',args.size): p.error('invalid size')
    if len(args.routes)!=len(set(args.routes)): p.error('use --repeat for duplicate routes')
    if 'profile' in args.routes and args.csv_frames: p.error('profile controls its own CSV length')
    if args.quality!='High' and any(r in ('atlas','journey') for r in args.routes):
        p.error('the normal controller uses its own isolated settings')
    folder=args.out.resolve()
    folder.mkdir(parents=True,exist_ok=False)
    (folder/'host').write_text(output('sw_vers')+output('system_profiler','SPDisplaysDataType')+output('sysctl','hw.memsize'))
    failed=0
    apps=[('a',args.app.resolve())]
    if args.candidate: apps.append(('b',args.candidate.resolve()))
    elif args.compare_street: apps.append(('b',args.app.resolve()))
    for i in range(args.repeat):
        for name in args.routes:
            for variant,app in apps:
                flags=list(args.flag)
                if args.compare_street and variant=='a': flags.append('-RecreateStreet')
                failed |= measure(folder/f'{name}-{i+1}{variant}',app,name,args,flags)
    from performance_report import report
    if not report(folder,args.check): failed=1
    return int(bool(failed))

if __name__=='__main__':
    raise SystemExit(main())
