"""Build an offline local review from retained proof directories. No requests or external fonts."""
import argparse, csv, html, json, os, re, statistics, math
from pathlib import Path
from PIL import Image, ImageStat
ap=argparse.ArgumentParser()
ap.add_argument('proof',type=Path)
ap.add_argument('output',type=Path)
a=ap.parse_args()
root=a.proof.resolve()
out=a.output.resolve()
out.mkdir(exist_ok=True,parents=True)
def href(p):return os.path.relpath(p,out)
escape=html.escape
def link(p,text):return '<a href="'+escape(href(p),quote=True)+'">'+escape(text)+'</a>'
def read(p):return p.read_text(errors='replace') if p.exists() else ''
def table(cols,rows):
    return '<div class="scroll"><table><thead><tr>'+''.join('<th>'+c+'</th>' for c in cols)+'</tr></thead><tbody>'+''.join('<tr>'+''.join('<td>'+str(v)+'</td>' for v in r)+'</tr>' for r in rows)+'</tbody></table></div>'
def score(image):
    with Image.open(image) as im:
        w,h=im.size
        roi=im.crop((int(.22*w),int(.2*h),int(.78*w),int(.76*h))).convert('L')
        return w,h,round(100*sum(roi.histogram()[:16])/(roi.width*roi.height),1),int(ImageStat.Stat(roi).median[0])
def meta(folder,key):
    found=re.search(r'FX_SHOT '+key+r' t=([\d.]+) h=([\d.]+) rain=([\d.]+) wet=([\d.]+) snow=([\d.]+) cover=([\d.]+) wind=([\d.]+) eye=([^\n]+)',read(folder/'run.log'))
    return found.groups() if found else None
runs=sorted((p.parent for p in root.glob('*/*/result.json')),key=lambda p:(p/'result.json').stat().st_mtime)
results={p:json.loads((p/'result.json').read_text()) for p in runs}
latest={p.name:p for p in runs if results[p]['ok'] and 'baseline' not in str(p.parent.name)}
pairs=[]
labels=dict(night='Night',day='Afternoon',wetvale='Highland rain',darkvale='Highland night',vale='Highland afternoon',dawn='Dawn',evening='Dusk',winter='Snow',wet='Rain',snowvale='Highland snow',noon='Noon',noonvale='Highland noon',dawnvale='Highland dawn',duskvale='Highland dusk')
titles=dict(InnDoor='Sun & Bell entrance',Wheel='Mill wheel',Refuge='East Bell',SunBell='Sun & Bell façade',Fountain='Market fountain',Canopy='Fir canopy',Under='East Bell rafters',RiverMouth='Lake outlet',Skyline='Mountain sky',EastFire='Campfire',Shops='Potter’s lane',Smoke='Chimneys',Arrival='Vale arrival',Bonfire='Gate bonfire',Brook='Brook',SouthSide='South crossing',NorthSide='North crossing',CartSide='Cart ford')
for group,label in labels.items():
    if group not in latest:continue
    for after in sorted(latest[group].glob('*.png')):
        key=after.stem
        af=meta(after.parent,key)
        if not af:continue
        stable=(key=='SunBell' and group=='night')
        if key=='SunBell' and not stable: continue
        old=root/('stable' if stable else 'old-'+group)
        if not old.exists():old=root/'r6-control-baseline'/group
        before=next(old.rglob('Survey054_SunBell.png' if stable else after.name),None)
        if not before:continue
        bf=meta(old,key)
        if not stable and (not bf or bf[-1]!=af[-1]):continue
        w,h,left,lo=score(before)
        x,y,right,hi=score(after)
        if (x,y)!=(w,h):continue
        caption='Earlier signed build · 22 h preset · same camera. The rebuilt control had an oversized resident prop here.' if stable else 'Rebuilt control · '+bf[1]+' h → '+af[1]+' h. Wind '+bf[6]+' → '+af[6]+'.'
        pairs.append(dict(id=key+'-'+group,title=titles.get(key,key)+' · '+label,old=href(before),new=href(after),w=w,h=h,
                    text=caption+' Rain '+af[2]+' · wetness '+af[3]+' · snow cover '+af[5]+'.',dark=[left,right],median=[lo,hi],log=href(after.parent/'run.log')))
for key,title in [('Till','Bank'),('Stacks','Library'),('Taproom','Sun & Bell hearth')]:
    if 'threshold' not in latest:continue
    after=latest['threshold']/('Market'+key+'.png')
    before=root/'r6-control-baseline'/'threshold'/after.name
    if not before.is_file() or not after.is_file() or not results.get(before.parent,{}).get('ok'):continue
    w,h,left,lo=score(before)
    x,y,right,hi=score(after)
    if (x,y)!=(w,h):continue
    pairs.append(dict(id=key+'-room',title=title+' · Night',old=href(before),new=href(after),w=w,h=h,
                  text='Rebuilt control and revised room tour · 21 h preset · same fixed room view.',
                  dark=[left,right],median=[lo,hi],log=href(after.parent/'run.log')))
priority=['InnDoor-night','Wheel-night','Refuge-wetvale','SunBell-night','Taproom-room','Stacks-room','Till-room','Fountain-day','Brook-vale','Smoke-evening','Bonfire-night','Lake-day','Portal-night','EastFire-darkvale','River-wet','Under-wetvale','Arrival-snowvale']
pairs.sort(key=lambda pair:priority.index(pair['id']) if pair['id'] in priority else 100)
(out/'pairs.json').write_text(json.dumps(pairs,indent=2))
presets=[]
for height in (1440,1080,720):
    for group,keys in [('night',['InnDoor','Wheel','Fountain','Portal','Bonfire','Smoke','Shops','Lake','SunBell']),
                       ('rain',['Refuge','Under','EastFire','Canopy','Brook','Arrival','CartSide','SouthSide','NorthSide'])]:
        for key in keys:
            row={}
            for tier in ('Low','Medium','High'):
                keyname=group+'-'+tier if height==1440 else f'{group}-{height}-{tier}'
                if height==1080 and tier=='High':keyname='night' if group=='night' else 'wetvale'
                run=latest.get(keyname)
                if not run:continue
                src=run/(key+'.png')
                view=re.search(r'FX_VIEW (\d+x\d+) scale=(\S+) shadows=(\d+) effects=(\d+) ssr=(\d+)',read(run/'run.log'))
                if src.exists() and view:row[tier]=[href(src),href(run/'run.log'),*view.groups()]
            if len(row)==3:presets.append(dict(title=titles.get(key,key)+' · '+group+' · '+str(height)+'p',data=row))
gallery=[]
def gallery_set(run,name,names=None):
    loc=latest.get(run)
    if not loc:return
    frames=[]
    files=[loc/('Market'+n+'.png') for n in names.split()] if names else sorted(loc.glob('*.png'))
    for f in files:
        if not f.is_file():continue
        caption=f.stem.removeprefix('Market')
        caption=re.sub(r'(?<=[a-z])(?=[A-Z])',' ',caption)
        frames.append([href(f),caption])
    if frames:gallery.append(dict(label=name,frames=frames,log=href(loc/'run.log'),size=results[loc]['size']))
# The supervised window session includes both frame-buffer stills and window views.
live=root/'interactive'/'second'
if (live.parent/'second.log').is_file():
    views=[('Window000','Title'),('Window003','Saved rain returns at 22:05'),('ScreenShot00002','Crossing the canal'),
        ('ScreenShot00004','Sprint past Linden Hill'),('ScreenShot00006','Arrival at the university'),
        ('Window004','Master Anselm'),('Window005','Court Mage during the change'),('Window006','Back in the street')]
    if all((live/(key+'.png')).is_file() for key,_ in views):
        gallery.append(dict(label='In play · night walk to Anselm',size='1280x720',log=href(live.parent/'second.log'),
            frames=[[href(live/(key+'.png')),name] for key,name in views]))
gallery_set('light','The light cycle','Dawn Noon Afternoon Rain Clearing Sunset Night')
gallery_set('season','The calendar and the thaw','Spring Summer Autumn Winter SnowStart SnowBuilding Snow SnowDusk SnowNight AfterSnow Settling WinterRest Thaw')
gallery_set('threshold','Rooms and thresholds','BellLane InnDoor Till Stacks Taproom')
gallery_set('light','Wind and moving water','Smoke SmokeLater Flags FlagsLater Lake Canal Wheel')
for run,name in [('snow-rooms','Shelter in winter'),('rain-rooms','Shelter in rain'),('mill','The river after dark'),
    ('lake','Lake Sunwell'),('portal-day','Starwater by day'),('portal-night','Starwater at night'),('lesson-close','Waylight and the wardrobe'),('classes','Character selection'),
    ('outfit','Equipment and trading'),('residents','Residents at night'),('pear','The evening pear delivery'),('roster','The Vale bestiary'),
    ('thief','Bell Thief'),('den-views','The clearings'),('narrow','Laptop'),('wide','Ultrawide'),('quiet','Reduced effects'),('day-rooms','Rooms by day'),('graphics','Graphics settings'),
    ('hud','HUD and labels'),('pointer','Pointer checks'),('details-rain','Rain on buildings'),('details-snow','Snow on buildings'),
    ('pack1','The field in fair weather'),('pack5','The field in rain'),('pack11','The field in snow')]:
    gallery_set(run,name)
for run,label in [('district-day','Sunwell by day'),('district-night','Sunwell by night')]:
    folder=latest.get(run)
    if not folder:continue
    frames=[[href(f),re.sub(r'(?<=[a-z])(?=[A-Z])',' ',f.stem[10:])] for f in sorted(folder.glob('Survey*.png'))]
    for begin,title in [(0,'Market and quay'),(32,'Civic buildings'),(64,'Mill and inn'),(97,'Bridges and outskirts')]:
        end={0:32,32:64,64:97,97:len(frames)}[begin]
        if frames[begin:end]:gallery.append(dict(label=label+' · '+title,frames=frames[begin:end],log=href(folder/'run.log'),size=results[folder]['size']))
checks=[]
timing=[]
for p in runs:
    datum=results[p]
    name=p.parent.name+'/'+p.name
    flags=read(p/'args')
    log=read(p/'run.log')
    q=re.findall('Priston graphics (\\w+) scale=(\\d+)',log)
    preset=(' '.join(q[0])+'%') if q else '—'
    pngs=sorted(p.glob('*.png'))
    files=(' <details><summary>'+str(len(pngs))+' stills</summary><div class="files">'+' '.join(link(f,f.stem) for f in pngs)+'</div></details>') if pngs else ''
    checks.append([link(p/'run.log',name),link(p/'args',datum['size']),preset,files,'Pass' if datum['ok'] else '<b>Check</b>'])
    if p.parent.name.endswith('control-baseline'):continue
    if not ('bench' in p.parent.name or 'baseline' in p.parent.name):continue
    valid=datum['ok'] and q and set(q)=={('High','100')} and datum['size']=='2560x1440' and '-UseFixedTimeStep' not in flags and not pngs
    valid=valid and 'AC Power' in read(p/'power.txt') and '-NoVSync' in log and '-FXMeasure' not in flags
    if (p/'power-end.txt').exists():valid=valid and 'AC Power' in read(p/'power-end.txt')
    if name.split('/')[-1].startswith('packs'):valid=valid and 'DenBench stars=5' in log
    status='Isolated' if valid and not datum['activity'] else 'Diagnostic'
    def add(key,n,m,t,w,g='',r='',gpu='',draw='',prims=''):
        timing.append([name,key,int(n),round(float(m),3),round(1000/float(m),1),round(float(t),3),w,g,r,gpu,draw,prims,status])
    for line in log.splitlines():
        if 'SunwellTime ' in line or 'FX_TIME ' in line:
            part=re.split('SunwellTime |FX_TIME ',line)[1].split()
            k=dict(x.split('=') for x in part[1:] if '=' in x)
            add(part[0],k['n'],k.get('ms',k.get('mean')),k['p95'],k.get('max',''),k.get('game',''),k.get('render',''),k.get('gpu',''),k.get('draws',''),k.get('prims',''))
    den={}
    for key,data in re.findall(r'DenFrame (\w+) ([\d. ]+)',log):
        den.setdefault(key,[]).append([float(v) for v in data.split()])
    for key,frames in den.items():
        t=sorted(v[0] for v in frames)
        add(key,len(t),statistics.mean(t),t[int(.95*len(t))],max(t),*[round(statistics.mean(v),2) for v in list(zip(*frames))[1:6]])
cols=['Run','Section','Frames','Mean ms','FPS','p95 ms','Max ms','Game','Render','GPU','Draws','Primitives','Load']
with (out/'frames.csv').open('w') as f:
    writer=csv.writer(f);writer.writerow(cols);writer.writerows(timing)
for row in timing:
    row[0]=link(root/row[0]/'run.log',row[0])
    if row[5]>16.67:row[5]='<b>'+str(row[5])+'</b>'
films=[]
for p in sorted((out/'clips').glob('*.mp4')):
    if not p.with_suffix('.json').exists(): continue
    info=json.loads(p.with_suffix('.json').read_text())
    films.append(dict(url=href(p),name=p.stem,size=info['size'],fps=info['fps'],s=info['seconds'],cuts=info['sections'],proof=href(p.with_suffix('.json'))))
order=['film-town','film-facing','film-inn','film-field','film-cycle','film-lake','film-portal','film-waylight','film-classes','film-solo','film-roster','film-thief','allpacks','five','quietpack','lowpack','film-small']
names=['Sunwell after dark','Sun & Bell · orbit toward the door','Sun & Bell · initial camera','The Vale in rain','Light and weather','Trout at the pier','Starwater','Waylight to the fountain','Seven player looks','Clover Knave','Windbell encounters','Bell Thief','Group encounters','Starfall against five','Starfall with reduced effects','Starfall on Low','Sunwell on Low with reduced effects']
for item in films:
    item['order']=len(order)
    for i,k in enumerate(order):
        if item['name'].startswith(k+'-'):
            item['order']=i
            item['name']=names[i]
            break
films.sort(key=lambda item:item['order'])
evidence=' · '.join(link(out/f,title) for f,title in [('summary.md','Review notes'),('cues.md','Effect inventory'),('acceptance.csv','Acceptance results'),('films.csv','Film manifest'),('sources.csv','Source versions'),('resources.csv','Cooked materials'),('district-day.jpg','Day survey'),('district-night.jpg','Night survey'),('districts.csv','District measurements'),('effects.csv','Cue checks'),('hits.csv','Confirmed hits'),('film-events.csv','Film cues'),('contacts.csv','Step offsets'),('geometry.csv','Combat geometry'),('comparison.csv','Baseline deltas')] if (out/f).is_file())
template=(Path(__file__).parent/'vfx_review.html').read_text()
for tag,value in dict(GALLERY=json.dumps(gallery),EVIDENCE=evidence,PAIRS=json.dumps(pairs),PRESETS=json.dumps(presets),FILMS=json.dumps(films),TIMING=table(cols,timing),CHECKS=table(['Test and log','Viewport and flags','Preset','Frames','Result'],checks),NOTES=escape(read(out/'notes.txt'))).items():
    template=template.replace('%%'+tag+'%%',value)
(out/'index.html').write_text(template)
print(len(pairs),'pairs,',len(films),'films,',len(checks),'checks,',len(timing),'timings')
