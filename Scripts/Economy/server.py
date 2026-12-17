"""Local-only Windbell operator process. Run one writer per directory."""
import argparse
import contextlib
import json
import os
from pathlib import Path
import re
import secrets
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

from ledger import Ledger, encode
from rules import BAG, BELL, DROPS, LEVELS, R, TOWN, Refused, installed, level, require
from world import items, mana_limit, offers, stats


def view(w, name, result, online):
    p = w['players'][name]
    site = p['site']
    den = w['dens'][site] if site >= 0 else None
    lvl = level(p['xp'])
    l = stats(p)
    first = next(iter(offers(w,name)),0)
    own = min((int(k) for k,v in w['orders'].items() if v['seller']==name), default=0)
    ask = w['orders'].get(str(first))
    market = f"{BAG[ask['kind']]} · {ask['price']} coins" if ask else 'No open offers'
    if own:
        market += f'    Yours #{own}'
    peers = [f"{n} L{level(w['players'][n]['xp'])}" for n in sorted(online)
             if n!=name and w['players'][n]['site']==site and not w['players'][n]['eta']]
    alive = 0
    if p['eta']:
        scene = f"On the road   ·   {(p['eta']+999)//1000} s"
    elif den:
        k = den['kind']
        alive = sum(1<<i for i,h in enumerate(den['hp']) if h)
        scene = R['species'][k]['name'] if k<=10 else DROPS[k]
        if not alive:
            scene += '   ·   Cleared. Move on to allow respawn.'
        elif k<=10:
            scene += '   ·   HP   '+' / '.join(map(str,den['hp']))
            if p['star']>w['clock']:
                scene += f"   ·   Starfall {(p['star']-w['clock']+999)//1000}s"
    else:
        scene = 'Sunwell   /   Market stalls' if site==TOWN else 'East Bell'
    denomination = 'coin' if p['coin']==1 else 'coins'
    bag = []
    for i,k in enumerate(BAG):
        text = f'{k}   × {len(items(p,i))}'
        if i<9 and R['goods'][i][1]:
            text += '   /   '+str(R['goods'][i][1])+' c'
        bag.append(text)
    return dict(result=result, seq=p['seq'], site=site, alive=alive, eta=p['eta'],
                look=p['look'], fighting=bool(den and name in den['fight']),
                ask=first, own=own, market=market, bag=bag, scene=scene+'    ·    '+p['note'],
                stats=f"Level {lvl}    ·    {p['xp']-l['before']} / {l['need']} XP    ·    {p['coin']} {denomination}",
                vitals=f"HP  {p['hp']} / {l['hp']}       Mana  {p['mana']} / {mana_limit(p)}       RES  {(p['res']+999)//1000}      "+(f"Party {p['party']}" if p['party'] else 'Solo'),
                peers='Nearby   ·   '+(', '.join(peers[:4]) or 'Just you'),
                gear=' / '.join(BAG[k] for k in p['worn']) or 'No gear equipped',
                balance=p['coin'], xp=p['xp'], inventory=p['bag'], hp=p['hp'], hunt=p['hunt'])


class Server(ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self, folder, port, speed=1):
        super().__init__(('127.0.0.1',port), Handler)
        self.folder = folder
        self.ledger = Ledger(folder/'world.sqlite',installed())
        self.seen = {}
        # A process restart loses network presence. Abandon unsettled fights
        # before accepting reconnects. Committed kills remain depleted.
        if any(d['fight'] for d in self.ledger.w['dens']):
            self.ledger.advance(0,int(time.time()),set())
        self.auth = {}
        for name in self.ledger.w['players']:
            profile = folder/(name+'.key')
            owner,token = profile.read_text().split()
            require(owner==name and token not in self.auth,'Invalid local identity')
            self.auth[token] = name
        self.lock = threading.Lock()
        self.speed = speed
        self.last = time.monotonic()
        self.metrics = (folder/'metrics.jsonl').open('a',buffering=1)
        print('READY',self.server_address,self.ledger.audit(),flush=True)

    def online(self):
        return {n for n,t in self.seen.items() if time.monotonic()-t < 4}

    def service_actions(self):
        with self.lock:
            start = time.monotonic()
            elapsed = int((start-self.last)*1000*self.speed)
            if elapsed < 50:
                return
            steps = min(10,elapsed//50)
            self.last = start-(elapsed%50)/(1000*self.speed)
            wall = int(time.time())
            if not self.online() and not any(d['fight'] for d in self.ledger.w['dens']):
                if any(d['expires']<=wall for d in self.ledger.w['orders'].values()):
                    self.ledger.advance(0,wall,set())
                return
            for _ in range(steps):
                self.ledger.advance(50,wall,self.online())
            print(encode(dict(steps=steps,ms=round((time.monotonic()-start)*1000,3),
                              interval=elapsed)),file=self.metrics)


class Handler(BaseHTTPRequestHandler):
    def log_message(self,*args):
        pass

    def setup(self):
        super().setup()
        self.connection.settimeout(4)

    def do_POST(self):
        host = self.server
        name = host.auth.get(self.headers.get('Authorization','').removeprefix('Bearer '))
        if not name or self.path!='/play' or self.headers.get('Origin'):
            self.send_error(403)
            return
        try:
            size = int(self.headers['Content-Length'])
            require(0<size<=1024 and self.headers.get_content_type()=='application/json','Invalid request')
            cmd = json.loads(self.rfile.read(size))
            require(isinstance(cmd,dict) and isinstance(cmd.get('op'),str),'Invalid command')
        except (ValueError, TypeError, RecursionError):
            self.send_error(400)
            return
        start = time.monotonic()
        with host.lock:
            host.seen[name]=time.monotonic()
            online = host.online()
            msg = ''
            if cmd != {'op':'view'}:
                try:
                    msg = host.ledger.apply(name,cmd,int(time.time()),online)
                except Refused as error:
                    msg = 'Rejected · '+str(error)
            reply = encode(view(host.ledger.w,name,msg,online)).encode()
            print(encode(dict(op=cmd['op'],rx=size,tx=len(reply),
                              ms=round((time.monotonic()-start)*1000,3))),file=host.metrics)
        with contextlib.suppress(BrokenPipeError,ConnectionResetError):
            self.send_response(200)
            self.send_header('Content-Type','application/json')
            self.send_header('Content-Length',str(len(reply)))
            self.send_header('Cache-Control','no-store')
            self.end_headers()
            self.wfile.write(reply)


@contextlib.contextmanager
def exclusive(folder):
    # A process lock also excludes offline maintenance during service.
    with (folder/'writer.lock').open('a+b') as f:
        if os.name=='nt':
            import msvcrt
            f.seek(0)
            msvcrt.locking(f.fileno(),msvcrt.LK_NBLCK,1)
        else:
            import fcntl
            fcntl.flock(f,fcntl.LOCK_EX|fcntl.LOCK_NB)
        yield


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('directory',type=Path)
    parser.add_argument('--port',type=int,default=18391)
    parser.add_argument('--enroll',nargs='+')
    parser.add_argument('--audit',action='store_true')
    parser.add_argument('--reverse',type=int)
    parser.add_argument('--speed',type=int,choices=[1,5,10],default=1,help='Test clock multiplier')
    a = parser.parse_args()
    os.umask(0o077)
    a.directory.mkdir(parents=True,exist_ok=True,mode=0o700)
    with exclusive(a.directory):
        if a.enroll or a.audit or a.reverse:
            ledger = Ledger(a.directory/'world.sqlite',installed())
            for name in a.enroll or []:
                require(re.fullmatch('[A-Za-z0-9_]{1,20}',name),'Bad profile')
                if name in ledger.w['players']:
                    continue
                with (a.directory/(name+'.key')).open('x') as f:
                    print(name,secrets.token_hex(32),file=f)
                ledger.enroll(name,int(time.time()))
            if a.reverse:
                ledger.reverse(a.reverse,int(time.time()))
            print(ledger.audit())
        else:
            with Server(a.directory,a.port,a.speed) as server:
                server.serve_forever(.02/a.speed)


if __name__=='__main__':
    main()
