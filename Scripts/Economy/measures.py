"""Cleared unit prices only. Vendor quotes and unfilled orders are never samples."""
from collections import Counter, defaultdict
import json
import sqlite3
import statistics as st
from rules import R

BASKET = {9:2, 10:1}


def screen(rows, links=()):
    linked={frozenset(pair) for pair in links}
    pairs=Counter()
    directed=set()
    flows=defaultdict(set)
    valid,flags=[],[]
    for t in sorted(rows,key=lambda x:x['day']):
        a,b,k=t['seller'],t['buyer'],t['kind']
        pair=frozenset((a,b))
        key=(t['day'],pair,k)
        pairs[key]+=1
        why=None
        if t.get('reversed') or a==b:
            why='reversed or self'
        elif pair in linked:
            why='linked profiles'
        elif (t['day'],b,a,k) in directed:
            why='two-way same day'
        elif pairs[key]>3:
            why='repeat pair'
        elif t.get('uid') and b in flows[t['uid']]:
            why='item returned'
        elif t['price']>100:
            why='outside review band'
        directed.add((t['day'],a,b,k))
        if t.get('uid'):
            flows[t['uid']].add(a)
        if why:
            flags.append((t.get('id'),why))
        else:
            valid.append(t)
    return valid,flags


def index(rows, day, start=1, links=()):
    valid,flags=screen(rows,links)
    def window(end):
        data=[t for t in valid if end-7<t['day']<=end and t['kind'] in BASKET]
        cost,got=0,0
        for k,q in BASKET.items():
            sample=[t for t in data if t['kind']==k]
            if (len(sample)>=5 and len({t['seller'] for t in sample})>=3 and
                    len({t['buyer'] for t in sample})>=3):
                cost+=q*st.median(t['price'] for t in sample)
                got+=1
        return (cost if end>=start+6 and got==len(BASKET) else None,got,len(data),
                len({t[x] for t in data for x in ['buyer','seller']}))
    price,got,n,accounts=window(day)
    base=window(start+6)[0]
    def change(age):
        old=window(day-age)[0]
        return round(100*(price/old-1),2) if price and old else None
    return dict(index=round(100*price/base,2) if price and base else None, cost=price,
                week=change(7),month=change(30),coverage=got,volume=n,people=accounts,
                excluded=len(flags),flags=flags[:16])


def telemetry(directory,links=()):
    db=sqlite3.connect((directory/'world.sqlite').resolve().as_uri()+'?mode=ro',uri=True)
    db.execute('BEGIN')
    w=json.loads(db.execute('select state from snapshot').fetchone()[0])
    rows,flags,undone=[],[],set()
    days=Counter()
    source=Counter()
    sinks=Counter()
    production=consumption=0
    grant=Counter()
    begin=0
    for rev,wall,reason,postings,moves,events in db.execute(
            'select rev,wall,reason,postings,moves,events from journal order by rev'):
        begin=begin or wall
        day=(wall-begin)//86400+1
        d=json.loads(postings)
        if d.get('issue'):
            source[reason]-=d['issue']
        if d.get('retired'):
            sinks[reason]+=d['retired']
        for before,after in json.loads(moves).values():
            production+=int(before is None and after[1]>=9)
            consumption+=int(after is None and before[1]>=9)
        for e in json.loads(events):
            code=e['id']
            if code.startswith('fill/'):
                rows.append(dict(e,day=day))
            if code.startswith('undo/'):
                undone.add('fill/'+code[5:])
            if code.startswith('kill/'):
                pool=R['species'][e['kind']]['coin']
                if sum(x[1] for x in e['awards'].values())!=pool:
                    flags.append([rev,'grant mismatch'])
                for n in e['awards']:
                    grant[n,wall//60]+=1
                    if grant[n,wall//60]==61:
                        flags.append([rev,'high kill count'])
        days[day]+=1
    for r in rows:
        r['reversed']=r['id'] in undone
    db.close()
    supply=sum(p['coin'] for p in w['players'].values())
    assert supply+w['treasury']==w['issue']-w['burn']
    timing=defaultdict(list)
    metrics=directory/'metrics.jsonl'
    for line in metrics.read_text().splitlines() if metrics.exists() else []:
        try:
            v=json.loads(line)
        except ValueError:
            continue
        if 'steps' in v:
            timing['tick'].append(v['ms']/v['steps'])
        else:
            timing['payload'].append(v['rx']+v['tx'])
            timing['view' if v['op']=='view' else 'command'].append(v['ms'])
    return dict(accounts=len(w['players']),supply=supply,issued=w['issue'],burn=w['burn'],
                treasury=w['treasury'],orders=len(w['orders']),source=source,sinks=sinks,flags=flags,
                xp=sum(p['xp'] for p in w['players'].values()),made=production,used=consumption,
                stock=production-consumption,
                turnover=sum(t['price'] for t in rows if not t['reversed']),trades=len(rows)-len(undone),
                prices=index(rows,max(days),links=links),timing={k:[len(v),round(st.median(v),3),round(sorted(v)[int(len(v)*.95)],3)]
                                                     for k,v in timing.items() if v})
