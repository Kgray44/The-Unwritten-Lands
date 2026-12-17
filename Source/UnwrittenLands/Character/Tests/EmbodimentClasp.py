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
    if stage in ("reach","withdraw"):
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
