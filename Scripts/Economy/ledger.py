"""SQLite single writer. Full snapshot and append-only economic journal commit together."""
import copy
import json
import re
import sqlite3
from collections import Counter

from rules import R, BAG, THRESHOLDS, checked, require, Refused
import world


def encode(x):
    return json.dumps(x, sort_keys=True, separators=(',',':'))


def balances(w):
    counts = {'issue':-w['issue'], 'retired':w['burn'], 'treasury':w['treasury']}
    stock = {}
    for n,p in w['players'].items():
        counts['coin/'+n] = checked(p['coin'])
        counts['xp/'+n] = checked(p['xp'],THRESHOLDS[-1])
        counts['hunt/'+n] = checked(p['hunt'])
        checked(p['hp'], world.stats(p)['hp'])
        checked(p['mana'], world.mana_limit(p))
        checked(p['res'], 1000*R['Reserve'])
        for uid,k in p['bag'].items():
            require(uid not in stock, 'Duplicate owner')
            stock[uid] = [n,checked(k,len(BAG)-1)]
        for k in range(3):
            require(len(world.items(p,k)) <= world.limit(p), 'Over capacity')
        for k in p['worn']:
            require(len(world.items(p,k))==1 and 3<=k<=6, 'Equipment mismatch')
    for o,d in w['orders'].items():
        uid = d['uid']
        require(uid not in stock and not uid.startswith('bound-'), 'Escrow conflict')
        stock[uid] = ['escrow/'+o,d['kind']]
    require(not sum(v for k,v in counts.items() if not k.startswith(('xp/','hunt/'))), 'Supply mismatch')
    return counts,stock


class Ledger:
    def __init__(self, path, enabled, fault=None):
        self.db = db = sqlite3.connect(path, check_same_thread=False)
        self.enabled = enabled
        self.fault = fault
        db.executescript('''
          PRAGMA journal_mode=WAL;
          PRAGMA synchronous=FULL;
          CREATE TABLE IF NOT EXISTS snapshot(id INTEGER PRIMARY KEY CHECK(id=1), state TEXT);
          CREATE TABLE IF NOT EXISTS journal(rev INTEGER PRIMARY KEY, wall INTEGER, game INTEGER,
            version INTEGER, actor TEXT, reason TEXT, postings TEXT, moves TEXT, events TEXT);
          CREATE TABLE IF NOT EXISTS awards(business TEXT PRIMARY KEY, rev INTEGER);
          CREATE TABLE IF NOT EXISTS requests(actor TEXT, nonce TEXT, seq INTEGER, payload TEXT,
            result TEXT, rev INTEGER, PRIMARY KEY(actor,nonce), UNIQUE(actor,seq));
        ''')
        data = db.execute('SELECT state FROM snapshot').fetchone()
        self.w = json.loads(data[0]) if data else world.fresh()
        require(self.w['version']==R['Version'], 'Snapshot needs migration')
        self.audit()
        db.execute('PRAGMA busy_timeout=5000')

    def audit(self):
        funds,stock = Counter(),{}
        for postings,moves in self.db.execute('SELECT postings,moves FROM journal ORDER BY rev'):
            funds.update(json.loads(postings))
            for uid,(before,after) in json.loads(moves).items():
                require(stock.get(uid)==before, 'Broken ownership chain')
                if after:
                    stock[uid]=after
                else:
                    del stock[uid]
        counts,items = balances(self.w)
        require({k:v for k,v in counts.items() if v}=={k:v for k,v in funds.items() if v}
                and stock==items, 'Journal diverged')
        for n,p in self.w['players'].items():
            seq = self.db.execute('SELECT count(*) FROM requests WHERE actor=?',(n,)).fetchone()[0]
            require(seq==p['seq'], 'Sequence gap')
        return dict(accounts=len(self.w['players']),units=len(items),issued=self.w['issue'],
                    retired=self.w['burn'],treasury=self.w['treasury'],
                    circulating=sum(p['coin'] for p in self.w['players'].values()),
                    escrow=len(self.w['orders']))

    def commit(self, new, actor, reason, wall, events, receipt=None):
        old,bag = balances(self.w)
        now,stock = balances(new)
        delta = {k:v-old.get(k,0) for k,v in now.items() if old.get(k,0)!=v}
        moves = {uid:[bag.get(uid),stock.get(uid)] for uid in bag.keys()|stock.keys()
                 if bag.get(uid)!=stock.get(uid)}
        with self.db as db:
            rev = db.execute('INSERT INTO journal VALUES(NULL,?,?,?,?,?,?,?,?)',
                             (wall,new['clock'],R['Version'],actor,reason,
                              encode(delta),encode(moves),encode(events))).lastrowid
            for event in events:
                db.execute('INSERT INTO awards VALUES(?,?)',(event['id'],rev))
            if receipt:
                db.execute('INSERT INTO requests VALUES(?,?,?,?,?,?)',(actor,*receipt,rev))
            if self.fault:
                self.fault(reason)
            db.execute('INSERT OR REPLACE INTO snapshot VALUES(1,?)',(encode(new),))
        self.w = new

    def enroll(self,name,wall):
        require(re.fullmatch('[A-Za-z0-9_]{1,20}',name), 'Invalid profile')
        new = copy.deepcopy(self.w)
        world.create(new,name)
        self.commit(new,name,'enroll',wall,[dict(id='starter/'+name)])

    def apply(self,name,cmd,wall,online):
        require(name in self.w['players'], 'Profile unavailable')
        require(isinstance(cmd,dict) and set(cmd)<= {'op','arg','price','key','seq','team'}, 'Unexpected input')
        nonce = cmd.get('key')
        require(isinstance(nonce,str) and re.fullmatch('[A-Za-z0-9_-]{8,64}',nonce),'Missing key')
        payload = encode(cmd)
        row = self.db.execute('SELECT payload,result FROM requests WHERE actor=? AND nonce=?',
                              (name,nonce)).fetchone()
        if row:
            require(row[0]==payload,'Request key reused')
            return row[1]
        seq = checked(cmd.get('seq'))
        require(seq==self.w['players'][name]['seq']+1, 'Stale command')
        new,events = copy.deepcopy(self.w),[]
        result = world.command(new,name,cmd,wall,online,self.enabled,events)
        new['players'][name]['seq'] = seq
        self.commit(new,name,cmd['op'],wall,events,(nonce,seq,payload,result))
        return result

    def advance(self,dt,wall,online):
        new,events = copy.deepcopy(self.w),[]
        world.tick(new,dt,wall,online,events)
        if events or any(a['fight'] or b['fight'] for a,b in zip(self.w['dens'],new['dens'])):
            self.commit(new,'server','tick',wall,events)
        elif new['clock']//1000 != self.w['clock']//1000:
            self.commit(new,'server','clock',wall,[])
        else:
            # Pure clock interpolation has no economic effects. A crash may
            # lose <1 second of elapsed travel or out-of-combat regen.
            self.w = new

    def reverse(self, order, wall):
        """Offline operator only. Reverse the most recent seller fill first."""
        new = copy.deepcopy(self.w)
        d = None
        undone = set()
        for events, in self.db.execute('SELECT events FROM journal ORDER BY rev DESC'):
            for e in json.loads(events):
                if e['id'].startswith('undo/'):
                    undone.add(e['id'][5:])
                if e['id']=='fill/'+str(order):
                    d=e
                    break
            if d:
                break
        require(d and str(order) not in undone, 'No reversible fill')
        s,b = new['players'][d['seller']],new['players'][d['buyer']]
        require(d['uid'] in b['bag'] and b['bag'][d['uid']]==d['kind'], 'Item moved')
        require(s['coin']>=d['net'], 'Proceeds spent')
        latest = [e['id'][5:] for row, in self.db.execute('SELECT events FROM journal ORDER BY rev DESC')
                  for e in json.loads(row) if e['id'].startswith('fill/') and
                  e['seller']==d['seller'] and e['id'][5:] not in undone]
        require(latest[0]==str(order), 'Reverse later sales first')
        s['coin']-=d['net']
        b['coin']+=d['price']
        s['bag'][d['uid']]=b['bag'].pop(d['uid'])
        s['carry']=(s['carry']-d['price']*R['FeeBps'])%10000
        s['route']=(s['route']-(d['price']-d['net'])*R['TreasuryPct'])%100
        new['burn']-=d['retired']
        new['treasury']-=d['treasury']
        self.commit(new,'operator','reverse',wall,[dict(id='undo/'+str(order))])
