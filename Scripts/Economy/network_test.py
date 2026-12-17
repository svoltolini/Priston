"""Run a disposable loopback server and three independent HTTP clients."""
import json
import multiprocessing as mp
from pathlib import Path
import socket
import sqlite3
import subprocess
import sys
import tempfile
import time
from urllib import request
import uuid


def client(folder, name, port, pipe):
    token = (folder/(name+'.key')).read_text().split()[1]
    url = f'http://127.0.0.1:{port}/play'
    headers = {'Authorization':'Bearer '+token, 'Content-Type':'application/json'}
    while True:
        message = pipe.recv()
        if message is None:
            break
        mode, payload = message
        raw = json.dumps(payload).encode()
        if mode=='drop':
            # Send a complete request, close without reading even one response byte.
            with socket.create_connection(('127.0.0.1',port)) as sock:
                sock.sendall((f'POST /play HTTP/1.0\r\nContent-Length: {len(raw)}\r\n'
                              f'Authorization: Bearer {token}\r\nContent-Type: application/json\r\n\r\n').encode()+raw)
            pipe.send(None)
            continue
        try:
            with request.urlopen(request.Request(url,data=raw,headers=headers), timeout=8) as r:
                pipe.send(json.load(r))
        except Exception as exc:
            pipe.send(str(exc))


def exercise(folder):
    print('Evidence',folder,flush=True)
    names = ['Aster','Birch','Cedar']
    with socket.socket() as reserve:
        reserve.bind(('127.0.0.1',0))
        port = reserve.getsockname()[1]
    base = [sys.executable,'-B',str(Path(__file__).with_name('server.py')),str(folder)]
    subprocess.run(base+['--enroll',*names],check=True)

    def boot():
        s = subprocess.Popen(base+['--port',str(port),'--speed','5'],stdout=subprocess.PIPE,text=True)
        line = s.stdout.readline()
        assert 'READY' in line,line
        print(s.pid,line.strip(),flush=True)
        return s

    clients, pipes = [],[]
    def connect(i):
        a,b = mp.Pipe()
        c = mp.Process(target=client,args=(folder,names[i],port,b))
        c.start()
        clients.insert(i,c)
        pipes.insert(i,a)
        print('client',names[i],c.pid,flush=True)

    def race(ids, commands):
        for i,cmd in zip(ids,commands):
            pipes[i].send(('normal',cmd))
        out = [pipes[i].recv() for i in ids]
        assert all(isinstance(v,dict) for v in out),out
        return out

    def views():
        return race(range(3),[{'op':'view'}]*3)

    def wait(predicate,timeout=45):
        end = time.monotonic()+timeout
        while time.monotonic()<end:
            state = views()
            if predicate(state):
                return state
            time.sleep(.045)
        raise AssertionError([(q['scene'],q['eta'],q['fighting']) for q in state])

    def ready():
        return wait(lambda vs:all(not v['eta'] and not v['fighting'] for v in vs))

    def commands(ids,ops,args):
        vs=views()
        return [dict(op=op,arg=a,seq=vs[i]['seq']+1,key=uuid.uuid4().hex)
                for i,op,a in zip(ids,ops,args)]

    def do(ids,ops,args=None,ok=True):
        if isinstance(ops,str):
            ops=[ops]*len(ids)
        result=race(ids,commands(ids,ops,args or [0]*len(ids)))
        if ok:
            assert all('Rejected' not in r['result'] for r in result),[r['result'] for r in result]
        return result

    def success(out):
        return [not r['result'].startswith('Rejected') for r in out]

    def sql(statement):
        with sqlite3.connect(folder/'world.sqlite') as db:
            return db.execute(statement).fetchall()

    server = boot()
    try:
        all3 = [0,1,2]
        for i in all3:
            connect(i)
        assert [v['balance'] for v in views()]==[0]*3
        do([0,1],'party')
        do(all3,'go',[71]*3)
        ready()
        do(all3,['star','star','act'])
        vs=ready()
        print('Contested Starfall',[(v['xp'],v['balance']) for v in vs],flush=True)
        assert vs[0]['xp']==vs[1]['xp']>0 and vs[2]['xp']==0
        n=vs[0]['balance']
        assert 3<=n<=5 and vs[1]['balance']==n
        assert sum(len(v['inventory'])-3 for v in vs)==n
        do(all3,'go',[67]*3)
        ready()
        gathered=do(all3,'act',ok=False)
        assert sum(success(gathered))==1
        gatherer=success(gathered).index(True)
        print('One gather',success(gathered),flush=True)
        do(all3,'go',[10,10,11])
        ready()
        # Guard first. The first enemy hit is on the guard. Support
        # consumes a real life potion before the following strikes.
        do([0],'guard')
        wait(lambda v:v[0]['hp']<80)
        do([1],'aid')
        do([0,2],'act')
        vs=ready()
        assert vs[0]['xp']==vs[1]['xp'] and vs[2]['balance']==1
        assert any(7>e.get('credit',{}).get('Birch',[0]*3)[2]>0
                   for row, in sql('select events from journal') for e in json.loads(row))
        print('Effective support',[(v['xp'],v['balance']) for v in vs],flush=True)
        # Both prospective buyers need enough earned funds to win the
        # listing AND brew and buy bread if they also won the plant.
        for site in (12,13):
            do([2],'go',[site])
            ready()
            do([2],'act')
            ready()
        do(all3,'go',[-1]*3)
        ready()
        before=views()[0]
        assert not success(do([0],'forge',ok=False))[0]
        assert views()[0]['inventory']==before['inventory']
        assert success(do([0],'list',[11]))==[True]
        order=views()[0]['own']
        assert not success(do([0],'take',[order],False))[0]
        race_out=do([1,2],'take',[order,order],False)
        assert sum(success(race_out))==1
        print('One fill',success(race_out),flush=True)
        assert len(sql("select * from awards where business like 'fill/%'"))==1
        do([0],'list',[11])
        do([0],'cancel',[views()[0]['own']])
        cmd=commands([0],['buy'],[3])[0]
        pipes[0].send(('drop',cmd))
        pipes[0].recv()
        wait(lambda v:v[0]['seq']==cmd['seq'])
        committed=views()[0]
        pipes.pop(0).send(None)
        clients.pop(0).join()
        server.kill()
        server.wait()
        server=boot()
        connect(0)
        duplicate=race([0],[cmd])[0]
        assert duplicate['result']=='Bought Trail boots'
        for k in ['inventory','balance','xp','seq']:
            assert duplicate[k]==committed[k]
        assert 'Rejected' in race([0],[dict(cmd,key=uuid.uuid4().hex)])[0]['result']
        do([0],'use',[3])
        do([0],'look')
        after=views()
        owners=[set(v['inventory']) for v in after]
        assert len(set.union(*owners))==sum(map(len,owners))
        assert 'Trail boots' in after[0]['gear'] and all('Trail boots' not in x['gear'] for x in after[1:])
        do([gatherer],'craft')
        assert 19 not in views()[gatherer]['inventory'].values()
        do([gatherer],'buy',[7])
        do([gatherer],'sell',[7])
        assert not success(do([gatherer],'sell',[7],False))[0]
        do([gatherer],'lesson')
        do([gatherer],'waylight')
        after=views()
        print('Restart, retry, private owners',[(v['balance'],len(v['inventory']),v['xp']) for v in after],flush=True)
        server.terminate()
        server.wait()
        subprocess.run(base+['--audit'],check=True)
        print('NETWORK PASS',flush=True)
    finally:
        if server.poll() is None:
            server.terminate()
            server.wait()
        for p in pipes:
            p.send(None)
        for p in clients:
            p.join(timeout=3)


if __name__=='__main__':
    exercise(Path(tempfile.mkdtemp(prefix='guild-run-',dir=sys.argv[1] if len(sys.argv)>1 else None)))
