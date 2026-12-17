"""Seeded synthetic planning model. No access to the write paths of the local server."""
import argparse
import json
import math
from pathlib import Path
import random
from statistics import mean
from collections import Counter,defaultdict

from measures import index, telemetry
from rules import R, SITES, LEVELS, THRESHOLDS, award, brew, fee, level, HERE


def q(xs,p=.5):
    if not xs:
        return None
    return round(sorted(xs)[math.ceil(p*len(xs))-1],2)


def battle(rank,lvl,k,num=1,pack=1,defence=0):
    """Stationary formation, front player takes hits. Model solo caster timing,
    pack mean bites, Starfall on cooldown and one basic per attacker."""
    r=R['ranks'][rank]
    stats=LEVELS[lvl]
    spell=R['species'][k]['caster']
    if pack==1:
        attacks=math.ceil(r['hp']/(num*stats['hit']))
        ms=R['Cast']+(attacks-1)*R['Basic']
        first,period=(R['FirstSpell'],R['RepeatSpell']) if spell else (R['First'],R['Repeat'])
        hits=max(0,math.ceil((ms-first)/period))
        hurt=hits*r['hit']
    else:
        hp=[r['hp']]*pack
        next_hit=[R['FirstPack']+j*R['Stagger'] for j in range(pack)]
        hurt=ms=0
        star=0
        while any(hp):
            burst=ms>=star
            if burst:
                star=ms+R['Cooldown']
            ms+=R['Star' if burst else 'Basic']
            target=next(i for i,v in enumerate(hp) if v)
            for i,v in enumerate(hp):
                if not v:
                    continue
                while next_hit[i]<ms:
                    hurt+=r['pack']
                    next_hit[i]+=(R['BiteMin']+R['BiteMax'])//2
                if burst or i==target:
                    hp[i]=max(0,v-num*stats['star' if burst else 'hit'])
    hurt=math.ceil(hurt*(100-defence)/100)
    death=hurt>=stats['hp']
    heal=(R['RestDelay']+max(0,math.ceil(hurt/R['Field'])-1)*R['RestTick']) if hurt else 0
    return ms/1000,hurt,death,heal/1000


def routes(cfg):
    out=[]
    for i,route in enumerate(R['routes']):
        out.append((route['name'], [k for k,x,y in route['sites']],route['m'],[1,1,3,4,6][i],1))
    for k,x,y in R['packs']:
        out.append((R['species'][k]['name']+' clearing',[k],54,k,4))
    out.extend([('Vale Wyrm',[9],100,7,1),('Bell Thief',[10],36,2,1)])
    rows=[]
    for title,kinds,metres,lvl,pack in out:
        for group in cfg['party']:
            xp=coins=deaths=hits=rest=fight=0
            travel=100*metres/R['Run']
            cooldown=0
            for k in kinds:
                rank=R['species'][k]['rank']
                s,h,d,heal=battle(rank,lvl,k,group,pack)
                hits+=h
                fight+=s
                deaths+=int(d)
                rest+=45 if d else max(0,heal-travel/len(kinds))
                cooldown=max(cooldown,R['PackRest'] if pack>1 else R['ranks'][rank]['rest'])
                if not d:
                    xp+=pack*award(rank,lvl,group)
                    coins+=pack*R['species'][k]['coin']/group
            cycle=max(travel+fight+rest+len(kinds),cooldown/cfg['availability'])
            rows.append(dict(name=title,level=lvl,party=group,xp=round(3600*xp/cycle),
                             coins=round(3600*coins/cycle,1),defeats=deaths,
                             seconds=round(cycle,1),damage=hits,travel=round(travel,1),
                             combat=round(fight,1),downtime=round(cycle-travel-fight,1),
                             pool=pack*len(kinds),personalMultiplier=group))
    for name in ('Sweetleaf','Silver rush'):
        rows.append(dict(name=name,level=1,party=1,xp=0,coins=0,defeats=0,damage=0,
                         seconds=R['HerbRest'],pool=2,unitsHour=round(7200*cfg['herbAvailability']/R['HerbRest'])))
    return rows


def maps(cfg):
    data=[]
    for m,(lo,hi,rare) in enumerate(R['maps']):
        level_at_border=lo+3
        def laps(shift):
            xp=deaths=elapsed=0
            for k,x,y in SITES[:66]:
                r=k+shift
                s,h,d,heal=battle(r,level_at_border,k,defence=cfg['future']['defencePercent'])
                deaths+=d
                elapsed+=s+max(8,heal if not d else 45)+1
                xp+=0 if d else award(r,level_at_border,1)
            return round(3600*xp/elapsed),5*deaths
        current,lost=laps(lo-1)
        previous,retreat=laps(lo-4) if m else (None,None)
        data.append(dict(map=m+1,lo=lo,hi=hi,rare=rare,level=level_at_border,
                         meanXP=round(mean(R['ranks'][k+lo-1]['xp'] for k,x,y in SITES[:66]),2),
                         rate=current,losses=lost,returnRate=previous,returnLosses=retreat,
                         rareTTK=battle(rare,level_at_border,9)[0],rareFatal=battle(rare,level_at_border,9)[2]))
    return data


def simulation(cfg,n,seed,bps):
    # Shared starter circuits, staggered sessions over a busy window. A player
    # represents their expected per-member share of a same-size active party.
    rng=random.Random(seed)
    cohorts=['new','regular','return','collector','hoarder','extreme','bot']
    probabilities=[.30,.30,.13,.14,.08,.04,.01]
    p=[]
    for i in range(n):
        c=rng.choices(cohorts,probabilities)[0]
        p.append(dict(id=i,cohort=c,group=rng.choice(cfg['party'][:4]),xp=0,coin=0,bag=Counter(),
                      carry=0,route=0,mins=0,gear=None,level2=None,earn=0,spent=0))
    costs=sum(R['goods'][k][1] for k in (3,4,5,7,0,1))+R['Forge']
    bundle=max(1,math.ceil(costs*cfg['gearPercent']/100))
    sold=produced=used=hours=issued=burn=treasury=turnover=offered=unmet=0
    fills=[]
    spread=[]
    results=[]
    peak_requests=peak_served=0
    mixes=[k for k,x,y in SITES[:20]]
    for day in range(1,max(cfg['days'])+1):
        active=[]
        for a in p:
            c=a['cohort']
            chance={'new':max(.08,.78**(day-1)), 'regular':.82,'return':.8 if day<4 or day>=29 else .02,
                    'collector':.72,'hoarder':.61,'extreme':1,'bot':1}[c]
            if rng.random()>chance:
                continue
            minutes=round(cfg['minutes']*rng.uniform(.55,1.5))
            if c in ('bot','extreme'):
                minutes=720 if c=='bot' else 180
            a['session']=minutes
            active.append(a)
        if not active:
            active=[p[0]]
            p[0]['session']=cfg['minutes']
        window=cfg['activeWindowHours']
        capacity=20*3600/R['ranks'][1]['rest']*window*cfg['availability']*cfg['instances']
        desired=sum(min(a['session'],60*window)*60/(8+2/a['group'])/a['group'] for a in active)
        load=min(1,capacity/max(1,desired))
        quiet_demand=sum(max(0,a['session']-60*window)*60/(8+2/a['group'])/a['group'] for a in active)
        offload=min(1,capacity*(24-window)/window/max(1,quiet_demand))
        peak_requests+=desired
        peak_served+=desired*load
        herbs=int(4*3600/R['HerbRest']*window*cfg['herbAvailability']*cfg['instances'])
        asks=defaultdict(list)
        bids=defaultdict(list)
        rng.shuffle(active)
        for a in active:
            minutes=a['session']
            group=a['group']
            hours+=minutes/60
            before=a['mins']
            a['mins']+=minutes
            c=a['cohort']
            # A session combines hunting with gathering and trade. Off-peak
            # hours beyond the busy window have a separate capacity limit.
            gather=.32 if c=='collector' else .05
            take=min(herbs,int(minutes*gather*60/30))
            a['bag'][19]+=take
            produced+=take
            herbs-=take
            seconds=minutes*60*(.90-gather)
            pressure=(min(60*window,minutes)*load+max(0,minutes-60*window)*offload)/minutes
            kills=int(seconds*pressure/(8+2/group))
            # Sample batches by rank to bound running time for 90-day runs.
            batches=Counter()
            for k in (1,2,3):
                count=kills*mixes.count(k)/len(mixes)
                batches[k]=int(count+rng.random())
            for k,count in batches.items():
                nominal=R['species'][k]['coin']*count/group
                gold=int(nominal*cfg['rewardPercent']/100+rng.random())
                units=int(count/group+rng.random())
                a['bag'][8+k]+=units
                produced+=units
                # Split batches whenever a threshold changes the XP penalty.
                xp=0
                left=count
                while left and a['xp']+xp<THRESHOLDS[-1]:
                    lvl=level(a['xp']+xp)
                    bonus=cfg['partyBonusPercent'] if group>1 else 100
                    unit=round(award(k,lvl,group)*bonus*cfg['rewardPercent']/10000)
                    if unit<1:
                        break
                    segment=min(left,math.ceil((THRESHOLDS[lvl]-a['xp']-xp)/unit))
                    xp+=unit*segment
                    left-=segment
                for metric,remaining,total in [('level2',THRESHOLDS[1]-a['xp'],xp),('gear',bundle-a['coin'],gold)]:
                    if a[metric] is None and total and total>=remaining:
                        a[metric]=before+minutes*(sum(batches[j] for j in range(1,k))+count*remaining/total)/max(1,sum(batches.values()))
                a['xp']=min(THRESHOLDS[-1],a['xp']+xp)
                a['coin']+=gold
                issued+=gold
                a['earn']+=gold
            if a['gear'] is not None and not a['spent'] and a['coin']>=bundle:
                a['coin']-=bundle
                burn+=bundle
                a['spent']=bundle
            if c!='hoarder':
                craft=min(a['bag'][19],a['bag'][11],a['coin']//cfg['recipeCost'])
                a['coin']-=craft*cfg['recipeCost']
                burn+=craft*cfg['recipeCost']
                a['bag'][19]-=craft
                a['bag'][11]-=craft
                used+=2*craft
                supplies=min(a['coin'],max(0,kills//25-len(brew(bool(a['spent'])))*craft))
                a['coin']-=supplies
                burn+=supplies
                if cfg.get('noMarket'):
                    continue
                k=rng.choice([9,10])
                if rng.random()<.52 and a['bag'][k]:
                    asks[k].append((rng.randint(2,7),a['id']))
                    offered+=1
                else:
                    willingness=min(12,2+int(math.log2(1+a['coin']/100)))
                    bids[k].append((min(a['coin'],rng.randint(2,willingness)),a['id']))
        for k in (9,10):
            sell=sorted(asks[k])
            buy=sorted(bids[k],reverse=True)
            if buy and sell:
                spread.append(sell[0][0]-buy[0][0])
            matched=0
            for (price,sid),(bid,bidder) in zip(sell,buy):
                if bid<price:
                    break
                s,b=p[sid],p[bidder]
                assert sid!=bidder and s['bag'][k]>0 and b['coin']>=price
                net,t,r,s['carry'],s['route']=fee(price,s['carry'],s['route'],bps,cfg['treasuryPercent'])
                s['coin']+=net
                b['coin']-=price
                s['bag'][k]-=1
                b['bag'][k]+=1
                treasury+=t
                burn+=r
                turnover+=price
                matched+=1
                sold+=1
                fills.append(dict(day=day,kind=k,price=price,seller=sid,buyer=bidder))
            unmet+=len(buy)-matched
        if day not in cfg['days']:
            continue
        wealth=sorted(a['coin'] for a in p)
        circulating=sum(wealth)
        assert min(wealth)>=0 and issued-burn==circulating+treasury
        stock=sum(sum(a['bag'].values()) for a in p)
        assert stock==produced-used
        prices=index(fills,day)
        prices.pop('flags')
        rate=circulating/hours
        row=dict(n=n,day=day,bps=bps,seed=seed,active=len(active),hours=round(hours,1),
                 coins=round(rate,2),xp=round(sum(a['xp'] for a in p)/hours,2),
                 issued=issued,burn=burn,treasury=treasury,supply=circulating,
                 perActive=round(circulating/len(active)),p50=q(wealth),p95=q(wealth,.95),
                 top=round(100*sum(wealth[-math.ceil(n*.1):])/max(1,circulating),2),
                 made=produced,used=used,stock=stock,trades=sold,turnover=turnover,
                 fill=round(100*sold/max(1,offered),1),shortage=unmet,spread=q(spread),
                 blocked=round(100*(1-peak_served/max(1,peak_requests)),1),prices=prices,afford=round(60*prices['cost']/rate,2) if prices['cost'] and rate else None,
                 budgets={**{k:round(rate*v/60) for k,v in cfg['future'].items() if k.endswith('Minutes')},
                          'eventXPAtLevel10':LEVELS[10]['need']*cfg['future']['eventXPPercentOfLevel']//100})
        for key in ['level2','gear']:
            times=[a[key] for a in p if a[key] is not None]
            row[key]=[q(times),q(times,.95),len(times)]
        row['cohorts']={c:dict(n=len(x),coin=q([a['coin'] for a in x]),level=q([level(a['xp']) for a in x]))
                        for c in cohorts if (x:=[a for a in p if a['cohort']==c])}
        results.append(row)
    return results


def sensitivity(cfg):
    tests=[('Reference',{}),('Two instances',dict(instances=2)),
           ('Half availability',dict(availability=cfg['availability']/2)),
           ('Half herb supply',dict(herbAvailability=cfg['herbAvailability']/2)),
           ('No market',dict(noMarket=True)),('Smaller rewards',dict(rewardPercent=90)),
           ('Solo',dict(party=[1])),('Pairs',dict(party=[2])),('Trios',dict(party=[3])),
           ('Five members',dict(party=[5])),('Ten members',dict(party=[10])),
           ('More group XP',dict(partyBonusPercent=125))]
    n=cfg['populations'][min(1,len(cfg['populations'])-1)]
    return [dict(label=title,**simulation(dict(cfg,**updates),n,cfg['seeds'][0],cfg['feeBps'][-1])[-1])
            for title,updates in tests]


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('output',type=Path)
    parser.add_argument('--settings',type=Path,default=HERE/'scenarios.json')
    parser.add_argument('--live',type=Path)
    parser.add_argument('--links',type=Path,help='Private JSON array of known linked account pairs for review')
    parser.add_argument('--packaged',type=Path,help='Independent real-time packaged test world')
    args=parser.parse_args()
    links=json.loads(args.links.read_text()) if args.links else []
    cfg=json.loads(args.settings.read_text())
    if not (0<cfg['availability']<=1 and 0<cfg['activeWindowHours']<=24 and
            0<=cfg['herbAvailability']<=1 and cfg['instances']>=1 and
            cfg['recipeCost']>=1 and all(1<=g<=32 for g in cfg['party'])):
        parser.error('Invalid availability, time window, instances, recipe or party size')
    data=dict(settings=cfg,routes=routes(cfg),maps=maps(cfg),catalogue=R,sensitivity=sensitivity(cfg),
              measured=telemetry(args.live,links) if args.live else None,
              packaged=telemetry(args.packaged) if args.packaged else None,
              runs=[v for n in cfg['populations'] for seed in cfg['seeds']
                    for bps in cfg['feeBps'] for v in simulation(cfg,n,seed,bps)])
    args.output.mkdir(exist_ok=True,parents=True)
    raw=json.dumps(data,ensure_ascii=False)
    (args.output/'results.json').write_text(raw)
    (args.output/'index.html').write_text((HERE/'dashboard.html').read_text().replace('/*DATA*/',raw.replace('<','\\u003c')))
    print(len(data['runs']),'scenarios',args.output/'index.html')


if __name__=='__main__':
    main()
