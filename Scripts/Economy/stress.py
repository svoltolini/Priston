"""Property exercise on an in-memory ledger. All client identities here are synthetic."""
import argparse
import json
from random import Random

from ledger import Ledger, encode
from rules import Refused


def run(seed=44, people=24, steps=2500):
    rng=Random(seed)
    l=Ledger(':memory:',set(range(1,13)))
    users=['actor%d'%i for i in range(people)]
    for n in users:
        l.enroll(n,0)
    accepted=refusals=replays=0
    for t in range(steps):
        online={n for n in users if rng.random()>.03}
        l.advance(500,t,online)
        n=rng.choice(users)
        p=l.w['players'][n]
        op=rng.choice(['act','act','act','star','aid','go','sprint','look','guard',
                       'party','buy','use','sell','list','take','craft','lesson','errand','forge'])
        k=rng.randrange(-1,21)
        if p['site']==-1 and rng.random()<.8:
            op='go'
        if op in ('go','sprint'):
            k=rng.choice([-1,0,1,10,12,67,71,72,74])
        if op=='act' and p['site']>=0 and not any(l.w['dens'][p['site']]['hp']):
            op,k='go',-1
        cmd=dict(key='retry%08d'%t,seq=p['seq']+1,op=op,arg=k)
        before=encode(l.w)
        try:
            settled=l.apply(n,cmd,t,online|{n})
        except Refused:
            assert before==encode(l.w)
            refusals+=1
        else:
            accepted+=1
            if t%3==0:
                once=encode(l.w)
                assert settled==l.apply(n,cmd,t,online|{n})
                assert once==encode(l.w)
                replays+=1
        if t%250==0:
            l.audit()
    result=dict(seed=seed,synthetic=True,steps=steps,accepted=accepted,
                refused=refusals,replayed=replays,**l.audit())
    l.db.close()
    return result


if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('--seed',type=int,default=44)
    args.add_argument('--people',type=int,default=24)
    args.add_argument('--steps',type=int,default=2500)
    print(json.dumps(run(**vars(args.parse_args()))))
