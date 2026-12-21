"""Regression cases for native campaign trace parsing."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Scripts'))
from field_results import validate, validate_defeat, validate_pressure


def events(stage, wins):
    outcomes=[(0,1,0)]*3+[(1,1,1),(0,5,4),(3,5,5),(1,5,5),(2,stage,wins),(0,1,0)]
    lines=['FIELD_STRANDS_UPLOAD_OK','WARHORSE back=']
    for n,(phase,level,total) in enumerate(outcomes):
        lines.append(f'Arena verify {n} : phase {phase}, round {level}, wins {total}')
    return '\n'.join(lines+['ARENA_VERIFY_END'])


class Replay(unittest.TestCase):
    def test_eliminated_after_crown(self):
        for level in (6,7,11):
            self.assertEqual(validate(events(level,level-1)),(level,level-1))

    def test_final_defeat(self):
        loss="\n".join(line for line in events(5,4).splitlines()
                         if "verify 5" not in line and "verify 6" not in line)
        self.assertEqual(validate_defeat(loss),(5,4))
        with self.assertRaises(ValueError):
            validate(loss)
        for bad in (loss+"TACTIC_END",events(6,5),loss.replace("verify 3","verify 2"),
                    loss.replace("wins 4","wins 3"),loss.replace("verify 8","missing")):
            with self.assertRaises(ValueError):
                validate_defeat(bad)

    def test_pressure(self):
        for stage in range(2,6):
            loss="\n".join(line for line in events(stage,stage-1).splitlines()
                             if "verify 5" not in line and "verify 6" not in line
                             and (stage==5 or "verify 4" not in line))
            line=f"RIVAL checkpoint=7 round={stage} t=14.5 guards=2 timed_tries=1"
            log=loss.replace("Arena verify 7",line+"\nArena verify 7")
            self.assertEqual(validate_pressure(log),(stage,stage-1))
            contact="BLADE_TOUCH fighter=0 n=2 part=1 goal=2 bone=-2 guard=1 speed=8.39 at=0.440"
            actor=f"CAST_GAZE outfit={stage-1} ready=1"
            timed=log.replace(line,actor+"\n"+contact+"\n"+line.replace("guards=2","guards=0"))
            self.assertEqual(validate_pressure(timed),(stage,stage-1))
            for bad in (timed.replace("fighter=0","fighter=1"),timed.replace("bone=-2","bone=13"),
                        timed.replace("guard=1","guard=0"),timed.replace("timed_tries=1","timed_tries=0"),
                        timed.replace(actor+"\n"+contact,contact+"\n"+actor),
                        timed.replace(actor,"CAST_GAZE outfit=0 ready=1")):
                with self.assertRaises(ValueError):
                    validate_pressure(bad)
            early=log.replace("WARHORSE back=","")
            if stage<4:
                self.assertEqual(validate_pressure(early),(stage,stage-1))
            else:
                with self.assertRaises(ValueError):
                    validate_pressure(early)
            for bad in (loss,log+"TACTIC_END",log.replace("guards=2","guards=0"),
                        log.replace("verify 7","verify 4"),events(6,5),
                        log.replace("verify 8","verify 1"),log.replace("phase 2","phase 1")):
                with self.assertRaises(ValueError):
                    validate_pressure(bad)
            with self.assertRaises(ValueError):
                validate(log)

    def test_no_false_success(self):
        ok=events(6,5)
        for log in (events(4,3),events(7,5),events(5,5),ok+'\nTACTIC_RESULT',
                    ok.replace('phase 3','phase 2'),
                    ok.replace('verify 8','verify 7'),
                    ok.replace('verify 5','skipped 5'),
                    ok.replace('ARENA_VERIFY_END',''),
                    ok.replace('round 1, wins 0','round 1, wins 1')):
            with self.subTest(log=log),self.assertRaises(ValueError):
                validate(log)


if __name__=='__main__':
    unittest.main()
