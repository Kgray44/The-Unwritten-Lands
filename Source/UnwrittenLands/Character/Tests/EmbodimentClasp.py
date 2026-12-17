"""Actual evaluated joints on both sides of the local handshake route."""
import math


def read_pose(u, pawns, components, stage, now, dressed, eyes):
    frames = [o.expression for o in components]
    assert len({s.ticket.export_text() for s in frames})==1
    assert all(s.gesture==u.ExplorerGesture.HANDSHAKE and
               s.invitation==u.ExplorerInvitation.HANDSHAKE for s in frames)
    zero = frames[0]
    assert all(abs(s.start_seconds-zero.start_seconds)<.001 and
               abs(s.end_seconds-zero.end_seconds)<.001 and
               (s.focus_point-zero.focus_point).length()<.01 for s in frames)
    assert abs(zero.end_seconds-zero.start_seconds-2.68)<.001
    target = zero.focus_point
    assert abs(target.z-(pawns[0].get_actor_location().z+pawns[1].get_actor_location().z)*.5-24.)<.5
    elapsed = now-zero.start_seconds
    palms,forward,up,elbows,thumbs,curl,wrist = [],[],[],[],[],[],[]
    for i,pawn in enumerate(pawns):
        pivot = pawn.get_actor_location()
        line = target-pivot
        length = math.hypot(line.x,line.y)
        assert length>40.
        fx,fy = line.x/length,line.y/length
        def dot(a,b):
            return (a.x*b.x+a.y*b.y+a.z*b.z)/(a.length()*b.length())
        def joint(name):
            return pawn.mesh.get_socket_location(name+"_r")
        hand,mid,ix,little = map(joint,("hand","middle_01","index_01","pinky_01"))
        thumb = joint("thumb_03")
        fore = hand-joint("lowerarm")
        aim = mid-hand
        span = little-ix
        palms.append(hand+aim*.58)
        forward.append((aim.x*fx+aim.y*fy)/aim.length())
        up.append(-span.z/span.length())
        elbows.append(joint("upperarm").z-joint("lowerarm").z)
        thumbs.append(thumb)
        wrist.append(dot(fore,aim))
        curl.append(dot(joint("middle_03")-joint("middle_02"),aim))
    gaps = [(palms[i]-palms[i+1]).length() for i in (0,2)]
    lifts = [p.z-target.z for p in palms]
    thumb_gap = [(thumbs[i]-thumbs[i+1]).length() for i in (0,2)]
    miss = [math.hypot(p.x-target.x,p.y-target.y) for p in palms]
    def r(numbers):
        return [round(n,3) for n in numbers]
    u.log(f"EMBODY_CLASP {stage} t={elapsed:.3f} gaps={r(gaps)} lift={r(lifts)} "
          f"miss={r(miss)} forward={r(forward)} down={r(up)} elbows={r(elbows)} "
          f"thumbs={r(thumb_gap)} wrist={r(wrist)} finger={r(curl)}")
    if stage in ("reach","clasp_withdraw"):
        assert min(gaps)>11.,gaps
        return elapsed
    assert min(gaps)>2.8 and max(gaps)<6. and max(miss)<3.6
    assert min(forward)>.94 and min(up)>.82 and min(elbows)>12.
    assert min(thumb_gap)>1.5 and min(wrist)>.46
    if stage in ("lift","dip"):
        assert max(curl)<.7
        if stage=="lift":
            assert min(lifts)>1.7 and max(lifts)<4.2
        else:
            assert max(lifts)<-1.5 and min(lifts)>-4.
        if dressed:
            fits = [p.get_component_by_class(u.ExplorerWardrobe) for p in pawns]
            assert min(f.greeting_smile for f in fits)>.8
            if eyes:
                assert all(1.45<f.convergence_degrees<1.90 for f in fits)
    return elapsed


class GripReel:
    """One uncut, fixed-step take, after the peer has accepted."""
    def __init__(self,start):
        self.start = start
        self.count = 0
        self.clearance = []
        self.gaps = []
        self.lift = []

    def frame(self,u,host,now):
        if self.count>=72:
            return
        age = now-self.start
        assert abs(age-(self.count+1)/24.)<.003, (self.count,age)
        pc = u.GameplayStatics.get_player_controller(host,0)
        if 1.04<=age<=2.02:
            people = u.GameplayStatics.get_all_actors_of_class(host,u.Character)
            assert len(people)==2
            poses, hands = [],[]
            for p in people:
                state = p.get_component_by_class(u.ExplorerExpression).expression
                assert state.gesture==u.ExplorerGesture.HANDSHAKE
                bones = p.mesh.get_socket_location
                palm = bones("hand_r")*.42+bones("middle_01_r")*.58
                poses.append(palm)
                points = [bones(f"{finger}_{j:02d}_r") for finger in
                          ("thumb","index","middle","ring","pinky") for j in (1,2,3)]
                hands.append([palm,bones("hand_r")]+points)
            self.gaps.append((poses[0]-poses[1]).length())
            self.lift.append((poses[0].z+poses[1].z)*.5)
            # Joint-to-joint spacing is a diagnostic, not surface collision.
            self.clearance.append(min((a-b).length() for a in hands[0] for b in hands[1]))
        u.SystemLibrary.execute_console_command(host,"Shot",pc)
        self.count += 1

    def verify(self,u):
        assert self.count==72 and len(self.lift)>=22
        span = max(self.lift)-min(self.lift)
        u.log(f"EMBODY_REEL_GRIP frames={self.count} contact={len(self.lift)} "
              f"gaps={min(self.gaps):.3f}/{max(self.gaps):.3f} stroke={span:.3f} "
              f"closest_joint={min(self.clearance):.3f}")
        assert min(self.gaps)>2.8 and max(self.gaps)<6. and 5.5<span<7.5
        assert min(self.clearance)>.3


def verify_route(source):
    """Check the shared test's top-level dispatch before starting two worlds."""
    import ast
    tree = ast.parse(source)
    branch, = [node for node in ast.walk(tree) if isinstance(node,ast.If)
               and ast.unparse(node.test)=="stage == 'join'"]
    steps, destinations = set(), {"join"}
    while True:
        test = branch.test
        assert isinstance(test,ast.Compare) and ast.unparse(test.left)=="stage"
        values = ast.literal_eval(test.comparators[0])
        for stage in (values if isinstance(values,tuple) else (values,)):
            assert stage not in steps, ("Duplicate step",stage)
            steps.add(stage)
        if not branch.orelse:
            break
        branch, = branch.orelse
    for node in ast.walk(tree):
        if not isinstance(node,ast.Call) or not isinstance(node.func,ast.Name) or node.func.id!="next_step":
            continue
        first = node.args[0]
        if isinstance(first,ast.IfExp):
            destinations.update([ast.literal_eval(first.body),ast.literal_eval(first.orelse)])
        elif isinstance(first,ast.Name) and first.id=="label":
            table, = [x.value.value for x in ast.walk(tree) if isinstance(x,ast.Assign)
                      and isinstance(x.value,ast.Subscript) and isinstance(x.value.value,ast.Dict)
                      and ast.unparse(x.value.slice)=="stage"]
            cues = ast.literal_eval(table)
            assert set(cues)<=steps and all(cue>0 for _,cue in cues.values())
            destinations.update(name for name,_ in cues.values())
        else:
            destinations.add(ast.literal_eval(first))
    assert steps==destinations, ("Unknown or unused steps",steps^destinations)
    return len(steps)


if __name__=="__main__":
    from pathlib import Path
    code = Path(__file__).with_name("EmbodimentExpression.py").read_text(encoding="utf8")
    print("PASS distinct expression steps with matching destinations",verify_route(code))
    for broken in (code.replace('"clasp_withdraw"','"withdraw"'),code.replace('next_step("reach",','next_step("lost",')):
        try:
            verify_route(broken)
        except AssertionError:
            continue
        raise AssertionError("Test accepted a conflicting step or absent destination")
    print("PASS duplicate and missing steps rejected")
