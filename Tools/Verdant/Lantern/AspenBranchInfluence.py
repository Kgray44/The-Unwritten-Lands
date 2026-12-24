"""Trial plan for only the three mature native aspen variants.
The young D and every spruce already qualified; preserve them exactly.
No original binary is modified. No release is authorized by authoring."""
import copy
MATURE=("A","B","C")
TRUNK="True"
def proposed(groups):
    assert len(groups)==3 and sum(g["is_trunk_group"]==TRUNK for g in groups)==1
    result=copy.deepcopy(groups)
    for old,new in zip(groups,result):
        assert old["use_dual_influence"]=="False" and abs(float(old["influence"])-.6)<1e-5
        if old["is_trunk_group"]!=TRUNK:
            # Native per-bone chain interpolation; keep the branch attachment
            # near its original setting while allowing the outer tips to flex.
            new.update(use_dual_influence="True",min_influence="0.72",max_influence="0.98",shift_top="0.0")
    return result
def consistent(before,after):
    target=proposed(before)
    for old,new,expected in zip(before,after,target):
        assert set(old)==set(new)==set(expected)
        for key,v in expected.items():
            if key in ("min_influence","max_influence","shift_top"):
                assert abs(float(v)-float(new[key]))<1e-5
            else:assert v==new[key]
    return True
