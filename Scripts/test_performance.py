import tempfile
from pathlib import Path
import unittest
from performance import metrics, rival
from performance_report import partition, passes, check_pans, presentation
from performance_gpu import join

class Tests(unittest.TestCase):
    def test_nearest_rank(self):
        r=metrics(range(1,101))
        self.assertEqual((r['p50'],r['p95'],r['p99'],r['worst']),(50,95,99,100))
        self.assertAlmostEqual(r['fps'],1000/50.5,places=4)
        self.assertEqual(metrics([16.67,33.33,50])['over50'],0)
        self.assertEqual(metrics([10,20,50])['over33'],1)
        self.assertEqual(metrics([10,20,50])['lost_ms'],36.66)
        for values in ([],[float('inf')],[0],[1,float('nan'),3]):
            with self.assertRaises(ValueError): metrics(values)

    def test_workload(self):
        self.assertFalse(rival([1,300,100,'Priston',True]))
        self.assertTrue(rival([2,0,100,'Priston',False]))
        self.assertTrue(rival([3,21,100,'UnrealEditor-Cmd',False]))
        self.assertFalse(rival([4,4,100,'UnrealEditor',False]))

    def test_presentation(self):
        states=['front_game=3 visible_game=2 visible_game=3','front_game=2 visible_game=2',
                'front_game=0 visible_game=3','thermal=0']
        self.assertEqual(presentation(states,{3}),(3,2,1))
        self.assertEqual(presentation(states,{4}),(3,0,0))
        self.assertEqual(presentation(['thermal=0'],{3}),(0,0,0))

    def test_budget_per_run(self):
        from contextlib import redirect_stdout
        from io import StringIO
        a=dict(run='a',quality='High',size='2560x1440',status='review')
        b=dict(a,run='b')
        row=dict(run='a',segment='market',budget='met')
        self.assertTrue(passes([a],[row],['market']))
        with redirect_stdout(StringIO()):
            self.assertFalse(passes([a,b],[row],['market']))
            self.assertFalse(passes([a],[row,dict(row,budget='miss')],['market']))
            self.assertFalse(passes([dict(a,status='diagnostic')],[row],['market']))
            self.assertFalse(passes([dict(a,quality='Low')],[row],['market']))

    def test_phases(self):
        frames=[dict(stage=0,world=1,scene=-1,page=0,travel=0,phase=p,time=i/10,ms=100)
                for i,p in enumerate([4]+[5]*41+[6,5])]
        sections=[(label,index,len(rows)) for label,index,rows in partition(frames,'exits')]
        self.assertIn(('Bank-exit',1,41),sections)
        self.assertIn(('Bank-exit',2,1),sections)
        self.assertIn(('Bank-exit-s4',1,10),sections)

    def test_stalled_exit(self):
        frames=[dict(stage=0,world=1,scene=-1,page=0,travel=0,phase=5,time=t) for t in (1,7.5)]
        blocks={key:rows for key,_,rows in partition(frames,'exits')}
        self.assertEqual(blocks['Bank-exit-following'],[])
        self.assertEqual(blocks['Bank-exit-crossing'],[frames[1]])

    def test_camera_stop(self):
        frames=[dict(frame=i+100,stage=1000+2*(i//336)+int(i%336>=96)) for i in range(7*336)]
        log=''.join(f'PerfSite View{i} frame={100+i*336}\n' for i in range(7))
        frames.append(dict(stage=1013,frame=100+7*336))
        self.assertFalse(check_pans(frames,log))
        log+='PristonTour PASS 2560x1440 Vale landscape'
        self.assertTrue(check_pans(frames,log))
        self.assertTrue(frames[-1]['pan_finish'])
        self.assertFalse(check_pans(frames[1:],log))

    def test_marker_alignment(self):
        with tempfile.TemporaryDirectory() as d:
            f=Path(d)/'device.csv'
            f.write_text('EVENTS,FrameTime,RHI/DrawCalls\nPriston_1_F42,10,0\n,12,0\nDoor_1_F44,37,0\n')
            r=join(f,[dict(run='market',segment='walk',visit=1,first=42,last=43,n=2)])[0]
            self.assertEqual(r['FrameTime'],11)
            self.assertEqual(r['RHI/DrawCalls'],'unavailable')
            f.write_text(f.read_text().replace('F44','F45'))
            with self.assertRaises(ValueError): join(f,[])

    def test_late_counter(self):
        with tempfile.TemporaryDirectory() as d:
            f=Path(d)/'device.csv'
            f.write_text('EVENTS,FrameTime\nPriston_1_F8,10\nDoor_1_F9,30,0.25\nEVENTS,FrameTime,Priston/GameThread/SetRoom\n')
            first=dict(run='exits',segment='start',visit=1,first=8,last=8,n=1)
            second=dict(first,segment='exit',first=9,last=9)
            results=join(f,[first,second])
            self.assertEqual([r['Priston/GameThread/SetRoom'] for r in results],['unavailable',0.25])

    def test_travel(self):
        frames=[dict(stage=0,world=w,scene=-1,page=0,travel=t,phase=0) for w,t in
                [(1,0),(1,1),(1,1),(2,0),(2,0),(2,1),(1,0)]]
        parts={k:len(block) for k,_,block in partition(frames,'road')}
        self.assertEqual(parts['load-Vale'],3)
        self.assertEqual(parts['load-Sunwell'],2)

    def test_post_load_intervals(self):
        frames=[dict(stage=0,world=w,scene=-1,page=0,travel=t,phase=0,time=i,ms=duration)
                for i,(w,t,duration) in enumerate([(1,0,10),(1,1,15),(2,0,1500),(2,0,24),
                                                    (2,1,9),(1,0,2300),(1,0,17),(1,0,10)])]
        durations={(k,i):[x['ms'] for x in block] for k,i,block in partition(frames,'road')}
        self.assertEqual(durations['load-Vale',1],[15,1500])
        self.assertEqual(durations['bell-arrival',1],[1500,24])
        self.assertEqual(durations['bell-arrival-after-load',1],[24])
        self.assertEqual(durations['town-arrival',2],[2300,17,10])
        self.assertEqual(durations['town-arrival-after-load',2],[17,10])
        self.assertNotIn(('town-arrival-after-load',1),durations)

    def test_opening(self):
        frames=[dict(stage=i,world=1,scene=-1,page=0,travel=0,phase=18) for i in (1,2,2,3,4,5,6)]
        parts={k:len(block) for k,_,block in partition(frames,'exits')}
        self.assertEqual(parts['market'],7)
        self.assertEqual(parts['market-opening'],3)

if __name__=='__main__':
    unittest.main()
