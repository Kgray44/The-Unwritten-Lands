"""Synthetic reader controls only. Never count these as in-game observations."""
import unittest
from BranchFall import read


def packet(trial):
    lines=["WOODLAND_RIVER_SITE id=77 form=202 xyz=0,0,0"]
    eye="REGION_EYE digest=845b1ddb detached=1 xyz=1,2,3"
    lines.append(eye)
    prefix="LogTemp: Display: ZEPHYR_"
    fields="slot=2 parent=77 kind=0"
    lines.append(f"{prefix}CROWN tick=100 {fields} form=202 mesh=SM_Folia_Bower "
                 "seat=1 row=6 tree=0,0,0,1,0 xyz=2.07,.40403,3.86691")
    for j in range(85):
        t=j+100
        phase=0 if j<72 else 2
        x=2.07+max(0,j-72)*.01
        z=3.86691-(j+1)*.053 if j<72 else .005
        key=f"tick={t} {fields} age={(j+1)/24:.7f}"
        prior=2 if j>72 else 0
        v=0 if j<72 else .24
        lines.append(f"{prefix}FALL {key} prior={prior} phase={phase} "
                     f"xyz={x:.5f},.40403,{z:.7f} incoming={x:.5f},.40403,{z:.7f} "
                     f"creek=1 height=0 depth=.2 current=.24,0 velocity={v},0 fold={int(trial and 72<=j<77)}")
        if j>=67:
            lines.append(f"{prefix}BRANCH_VIEW {key} scale=1 low_mm=0")
    lines.append(eye)
    return "\n".join(lines)


class Trial(unittest.TestCase):
    def test_controls(self):
        for trial in (True,False):
            data=packet(trial)
            result,=read(data,trial,True)
            self.assertEqual((result["contact"],result["drift_cm"],result["projected"]),(172,12,18))
            with self.assertRaises(ValueError):
                read(data,not trial)

    def test_reject(self):
        data=packet(True)
        for old,new in [("CROWN ","INCOMING "),("seat=1","seat=3"),("SITE id=77","SITE id=78"),
                        ("REGION_EYE","MISSING"),("form=202","form=302"),
                        ("tree=0,0,0","tree=0,1,0"),("parent=77","parent=18"),("age=0.0416667","age=1"),
                        ("FALL tick=139","FALL tick=140"),("prior=0 phase=2","prior=1 phase=2"),
                        ("phase=2","phase=1"),("fold=1","fold=0"),("velocity=0.24","velocity=-0.24"),
                        ("xyz=2.08000","xyz=2.09000"),("BRANCH_VIEW tick=172","IGNORED tick=172"),
                        ("age=3.0416667 scale=1 low_mm=0","age=3.0416667 scale=1 low_mm=-3")]:
            with self.subTest(old=old):
                self.assertIn(old,data)
                with self.assertRaises((ValueError,KeyError)):
                    read(data.replace(old,new,1),True,True)


if __name__=="__main__":
    unittest.main()
