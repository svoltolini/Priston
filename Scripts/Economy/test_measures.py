import json
from pathlib import Path
import unittest

from measures import screen,index
from simulate import simulation, maps, routes


class Reporting(unittest.TestCase):
    def test_sparse_and_basket(self):
        rows=[]
        for day in [1,24,31]:
            for k in [9,10]:
                for i in range(5):
                    rows.append(dict(day=day,kind=k,price=2 if day==1 else 4,
                                     seller=i,buyer=i+5))
        self.assertIsNone(index(rows[:9],7)['index'])
        self.assertIsNone(index([],37)['week'])
        data=index(rows,37)
        self.assertEqual((data['index'],data['week'],data['month']),(200,0,100))
        # A lone high print inside the review band cannot move the median.
        rows.append(dict(day=33,kind=9,price=80,seller=33,buyer=45))
        self.assertEqual(index(rows,37)['cost'],12)

    def test_review(self):
        a=dict(day=2,seller=1,buyer=2,kind=10,price=5)
        clean,flags=screen([a,dict(a,price=101),dict(a,seller=2,buyer=1),
                            dict(a,seller=8,buyer=4),dict(a,day=4),dict(a,day=8,kind=11)],
                           [(4,8)])
        self.assertEqual(len(flags),3)
        self.assertEqual(len(clean),3)
        self.assertFalse(screen([dict(a,day=i) for i in range(8)])[1])
        self.assertEqual(len(screen([a]*10)[0]),3)
        self.assertEqual(len(screen([dict(a,uid='1'),dict(a,uid='1',day=3,seller=2,buyer=1)])[1]),1)

    def test_projection(self):
        cfg=json.loads(Path(__file__).with_name('scenarios.json').read_text())
        atlas=maps(cfg)
        self.assertEqual(len(atlas),20)
        self.assertTrue(all(b['meanXP']>a['meanXP'] for a,b in zip(atlas,atlas[1:])))
        self.assertAlmostEqual(atlas[-1]['meanXP'],1442.59,2)
        self.assertEqual(len(routes(cfg)),52)
        base=dict(cfg,days=[1,7])
        a,b=[simulation(dict(base,instances=i),120,44,0)[-1] for i in [1,2]]
        self.assertGreater(a['blocked'],b['blocked'])
        self.assertLess(a['issued'],b['issued'])
        self.assertEqual(a['treasury'],0)
        self.assertEqual(a['supply'],a['issued']-a['burn'])
        self.assertEqual(a['made']-a['used'],a['stock'])


if __name__=='__main__':
    unittest.main()
