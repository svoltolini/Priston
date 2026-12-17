"""Sequential UE 5.9 Mac checks. Run from a private package root with a fresh --out path.
Use --userdata in the app's writable data container. The user's own profile is never selected.
No internet, Python game dependency, or time scaling in performance checks.
"""
import argparse, csv, hashlib, json, os, re, shutil, struct, subprocess, time
from pathlib import Path

P=argparse.ArgumentParser()
P.add_argument('suite',choices=['review','regression','movies','bench','short','fallback','controls','field'])
P.add_argument('--out',required=True,type=Path)
P.add_argument('--userdata',type=Path,default=Path.home()/'Library/Containers/io.github.svoltolini.Priston/Data/PristonFX')
P.add_argument('--only',nargs='+')
a=P.parse_args()
root=Path(__file__).resolve().parents[1]
out=a.out.resolve()
out.mkdir(exist_ok=True,parents=True)
W='2560x1440'
D='1920x1080'
S='1280x720'
N='1728x1117'
jobs=[]
def add(label,size,flags='',mode='screenshots',fps=30,quality='High',audio=False):
    args=['-RenderOffScreen','-DeterministicAudio' if audio else '-NoSound','-GraphicsPreset='+quality]
    if fps: args+=['-UseFixedTimeStep','-FPS='+str(fps)]
    if '-ValeSeed=' not in flags: args+=['-ValeSeed=44']
    jobs.append((label,size,mode,args+flags.split()))
def series():
    for label,flags in [('night','-MarketHour=22'),('wetvale','-ValeWalk -MarketRain -MarketHour=14'),
       ('day','-MarketHour=14'),('vale','-ValeWalk -MarketHour=14'),('wet','-MarketRain -MarketHour=14'),
       ('winter','-MarketSnow -MarketHour=15'),('evening','-MarketHour=17.25'),('dawn','-MarketHour=6.75'),
       ('noon','-MarketHour=12'),('noonvale','-ValeWalk -MarketHour=12'),
       ('dawnvale','-ValeWalk -MarketHour=6.75'),('duskvale','-ValeWalk -MarketHour=17.25'),
       ('darkvale','-ValeWalk -MarketHour=22'),('snowvale','-ValeWalk -MarketSnow -MarketHour=14')]:
        add(label,D,'-FXSurvey '+flags)
if a.suite=='short':
    add('normal',W,'','tour',0)
    add('threshold',D,'-LaneViews -MarketHour=21 -RoomWalk -FXLog')
    add('vale-road',S,'-ValeWalk -ValeRoad -ClassVale -FXLog','tour')
    add('five',S,'-ValeWalk -ValeReel -FoxReel -MarketHour=14 -FXMeasure','tour')
elif a.suite=='controls': series()
elif a.suite=='review':
    series()
    for q in ('Low','Medium','High'):
        add('night-'+q,W,'-FXSurvey -MarketHour=22',quality=q)
        add('rain-'+q,W,'-FXSurvey -ValeWalk -MarketRain -MarketHour=14',quality=q)
    add('quiet',S,'-FXSurvey -MarketHour=22 -ReducedEffects')
    add('narrow',N,'-FXSurvey -MarketHour=12')
    add('wide','2560x1080','-FXSurvey -ValeWalk -MarketHour=6.75')
    add('district-day',D,'-TownViews -DistrictSurvey -MarketHour=14')
    add('district-night',D,'-TownViews -DistrictSurvey -MarketHour=22')
elif a.suite=='regression':
    add('light',W,'-MarketCycle -TownViews')
    add('season',D,'-SeasonCycle')
    add('transitions',S,'-RoomWalk -MarketRain -MarketHour=21 -FXRoomStress -PlayerBench','tour')
    add('climate',S,'-ClimateTravel','tour')
    add('snow-rooms',D,'-RoomWalk -MarketSnow')
    add('rain-rooms',S,'-RoomWalk -MarketRain -MarketHour=14')
    add('day-rooms',S,'-RoomWalk -MarketHour=14')
    add('mill',D,'-RiverViews -MarketHour=22 -MillWalk -AudioTrace',audio=True)
    add('lake',D,'-LakeWalk -FishWatch -AudioTrace -MarketHour=14',audio=True)
    add('portal-day',D,'-PortalWalk -MarketHour=11')
    add('portal-night',D,'-PortalWalk -MarketHour=22')
    add('waylight',D,'-WaylightWalk -MarketHour=15 -FXLog',audio=True)
    add('lesson-close',S,'-WaylightWalk -FXClassAtLesson -MarketHour=22 -MarketRain -AudioTrace -FXLog',audio=True)
    add('pear',S,'-PearWalk -MarketHour=17.69 -FXLog',audio=True)
    add('access',S,'-PearWalk -ResidentAccess -MarketHour=15 -FXLog -AudioTrace','tour',30,'High',True)
    add('midnight',S,'-PearWalk -InterruptRound -MidnightRound -MarketHour=17.69 -FXLog','tour',30,'High',True)
    add('outfit',D,'-OutfitWalk -MarketHour=15 -FXLog',audio=True)
    add('residents',D,'-ResidentsWalk -MarketHour=21',audio=True)
    add('graphics',N,'-GraphicsWalk')
    add('hud',N,'-HudWalk -MarketHour=13',audio=True)
    add('classes',D,'-ClassWalk -MarketHour=15 -FXLog')
    add('pointer',W,'-PointerWalk')
    add('details-rain',S,'-DetailViews -MarketRain')
    add('details-snow',S,'-DetailViews -MarketSnow')
    add('sound',S,'-SoundCheck','tour',30,'High',True)
    # Complete the smaller viewport matches alongside the 1440p review.
    # The standard survey already records 1080p High at the same hour and seed.
    for height,size in ((720,S),(1080,D)):
        for tier in ('Low','Medium','High'):
            if tier=='High' and size==D:continue
            add(f'night-{height}-{tier}',size,'-FXSurvey -MarketHour=22',quality=tier)
            add(f'rain-{height}-{tier}',size,'-FXSurvey -ValeWalk -MarketRain -MarketHour=14',quality=tier)
elif a.suite=='field':
    add('lock',S,'-ValeWalk -FXStarChecks -FXLog','tour')
    add('den',S,'-ValeWalk -ValeReel -DenChecks','tour')
    add('den-views',S,'-ValeWalk -ValeReel -DenViews')
    add('study-near',S,'-ValeWalk -PlayerStudy -PlayerNear -MarketHour=22 -FXLog','tour',60)
    add('roster',D,'-ValeWalk -MonsterWalk -MarketHour=14 -FXLog')
    add('thief',S,'-ValeWalk -BellThiefWalk -MarketHour=14')
    for rate in (30,60):
        add('study'+str(rate),S,'-ValeWalk -PlayerStudy -MarketHour=14 -FXLog','tour',rate)
        add('interrupt'+str(rate),S,'-ValeWalk -PlayerInterrupt -FXLog','tour',rate)
    add('contacts',S,'-ValeWalk -PlayerMobility -MarketSnow -AudioTrace -FXLog','tour',30,'High',True)
    add('wetsteps',S,'-ValeWalk -PlayerMobility -MarketRain -AudioTrace -FXLog','tour',60,'High',True)
    for n,flag in [(1,''),(5,'-MarketRain'),(11,'-MarketSnow')]:
        add('pack'+str(n),S,f'-ValeWalk -ValeSeed={n} -MarketHour=14 -FXLog '+flag)
    for lane in (6,7,8):
        add('crossing'+str(lane),S,f'-ValeWalk -ValeCircuit={lane} -FXLog -MarketRain -MarketHour=14','tour')
    add('road',S,'-ValeWalk -ValeRoad','tour')
    add('allpacks',S,'-ValeWalk -ValeReel -MarketHour=14','tour')
    add('quietpack',S,'-ValeWalk -ValeReel -FoxReel -MarketHour=14 -ReducedEffects','tour')
    add('lowpack',S,'-ValeWalk -ValeReel -FoxReel -MarketHour=14','tour',30,'Low')
elif a.suite=='movies':
    for label,flags in [('town','-FXSurvey -MarketHour=22'),('field','-FXSurvey -ValeWalk -MarketHour=14 -MarketRain'),
        ('inn','-RoomWalk -MarketHour=21'),('lake','-LakeWalk -FishWatch -MarketHour=14'),
        ('portal','-PortalWalk -MarketHour=22'),('waylight','-WaylightWalk -MarketHour=15'),
        ('cycle','-MarketCycle'),('small','-FXSurvey -MarketHour=22 -ReducedEffects')]:
        add('film-'+label,S,'-FXFilm '+flags,'tour',60 if label=='lake' else 30,'Low' if label=='small' else 'High',label=='waylight')
    add('film-facing',S,'-FXFilm -RoomWalk -MarketHour=21 -FXInnView','tour')
    add('film-solo',S,'-ValeWalk -ValeReel -KnaveReel -MarketHour=14','tour')
    add('film-thief',S,'-ValeWalk -ValeReel -BellThiefWalk -MarketHour=14','tour')
    add('film-roster',S,'-ValeWalk -ValeReel -RosterReel -MarketHour=14','tour')
    add('film-classes',S,'-ValeWalk -PlayerStudy -PlayerFilm -FXLog -MarketHour=14','tour')
elif a.suite=='fallback':
    add('basic',D,'','tour',0)
    add('empty',S,'-ValeWalk -ValeRoad')
    add('people',S,'-ResidentsWalk -BaseCast -MarketHour=15',audio=True)
    add('traveller',S,'-MageViews -BaseCast')
else:
    for i in (1,2):
        for name,flags in [('market','-SunwellBench -PlayerBench -MarketHour=15'),('rooms','-SunwellBench -PlayerBench -RoomWalk -MarketHour=15'),
            ('mill','-SunwellBench -MillWalk -MarketHour=14 -MarketRain'),('field','-ValeWalk -FXSurvey -FXBench -MarketHour=14 -MarketRain'),
            ('packs','-ValeWalk -ValeReel -MonsterBench -MarketHour=14'),('dense','-SunwellBench -CollegeWalk -MarketHour=15')]:
            add(name+str(i),W,flags,'tour',0)
    add('with-audio',W,'-SunwellBench -MarketHour=15','tour',0,'High',True)
if a.only: jobs=[j for j in jobs if j[0] in a.only]
assert jobs
def activity():
    raw=subprocess.check_output(['ps','-axo','pid,state,comm'],text=True)
    return [s.strip() for s in raw.splitlines() if len(s.split())>=3 and not s.split()[1].startswith(('T','Z')) and re.search(r'(/Priston|dotnet|/clang\+\+|/UnrealEditor-Cmd|/ShaderCompileWorker|/ffmpeg[^/]*)$',s)]
for label,size,mode,args in jobs:
    if (out.parent/'PAUSE').exists(): break
    dest=out/label
    if (dest/'result.json').exists():continue
    dest.mkdir(exist_ok=True)
    user=a.userdata/(out.name+'-'+label)
    if user.exists() and any(user.iterdir()):raise RuntimeError('Choose a new run name for '+str(user))
    user.mkdir(exist_ok=True,parents=True)
    if a.suite=='bench':
        while activity():
            if (out.parent/'PAUSE').exists(): raise SystemExit(0)
            time.sleep(5)
    before=activity()
    if a.suite=='bench' and '-DeterministicAudio' in args:
        args.remove('-DeterministicAudio')
        # Normal live mixer and default output device.
    def supply():
        return ''.join(subprocess.check_output(['pmset','-g',cmd],text=True) for cmd in ('batt','therm'))
    (dest/'power.txt').write_text(supply())
    env=dict(os.environ,PRISTON_TOUR_SIZE=size)
    cmd=['./Scripts/mac.sh',mode,'-UserDir='+str(user)+'/',*args]
    (dest/'args').write_text(size+' '+' '.join(cmd))
    print('START',label,flush=True)
    start=time.monotonic()
    with (dest/'status.txt').open('w') as fp:
        proc=subprocess.Popen(cmd,cwd=root,env=env,stdout=fp,stderr=subprocess.STDOUT)
        other=set(before)
        while proc.poll() is None:
            try: proc.wait(timeout=2)
            except subprocess.TimeoutExpired:
                if a.suite=='bench':
                    active=activity()
                    games=[x for x in active if x.endswith('/Priston')]
                    other.update(x for x in active if x not in games or len(games)>1)
    (dest/'power-end.txt').write_text(supply())
    log=root/'Saved'/'Logs'/(mode+'.log')
    shutil.copy2(log,dest/'run.log')
    text=log.read_text(errors='replace')
    saved=user/'Saved'
    for f in saved.rglob('*'):
        if f.is_file() and f.suffix in ('.png','.bgra','.pcm','.csv'):
            target=dest/f.name
            if target.exists(): raise RuntimeError('Repeated media path '+str(target))
            shutil.move(str(f),target)
    shapes={p.name:'%dx%d'%struct.unpack('>II',p.open('rb').read(24)[16:24]) for p in dest.glob('*.png')}
    passline=next((s.split('PristonTour PASS ')[-1] for s in text.splitlines() if 'PristonTour PASS ' in s),'')
    errors=[s for s in text.splitlines() if 'PristonTour FAIL' in s or 'LogStreaming: Error:' in s or 'Failed to compile Material' in s]
    if a.suite=='movies' and not next(dest.glob('*.bgra'),None):errors.append('No captured frames')
    if a.suite=='bench' and not any(x in text for x in ('SunwellTime ','FX_TIME ','DenFrame ')):errors.append('No timing samples')
    okay=not proc.returncode and passline.startswith(size+' ') and not errors and all(v==size for v in shapes.values())
    result=dict(ok=okay,passed=passline,seconds=round(time.monotonic()-start,2),size=size,
        images=shapes,errors=errors[:6],activity=sorted(other),code=proc.returncode)
    (dest/'result.json').write_text(json.dumps(result,indent=2))
    print('PASS' if okay else 'CHECK',label,passline,errors[:1],len(shapes),flush=True)
    if proc.returncode in (139,-11,134):break
