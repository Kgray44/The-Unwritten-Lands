"""Check the 60 Hz Windward descent, without confusing cosmetic response with pawn travel."""
import json
import math
from pathlib import Path
import sys
from StepReport import read, compare


def analyze(still, previous, revised):
    # Validate the original two arms including their existing motion bounds.
    baseline=compare(still,previous)
    _,fixed=read(still,"steady")
    scene,old=read(previous,"natural")
    new_scene,new=read(revised,"natural")
    if scene!=new_scene:
        raise ValueError("Different scene")
    same=max(abs(a[i]-b[i]) for a,b in zip(old,new) for i in (*range(13),14))
    if same>.001:
        raise ValueError(f"Travel, aim or horizontal view mismatch {same}")
    first=baseline["landing_frame"]
    v=-old[first-1][5]
    step=old[first][2]-old[first-1][2]
    if not 200.<v<1200. or not -v/60.<=step<=0.:
        raise ValueError("Expected a descending contact")
    elapsed=-step/v
    weight=.75*min(1.,(v-200.)/480.)

    def dip(t):
        return 1.6*weight*(t/.065)*math.exp(1.-t/.065) if 0<t<.8 else 0.

    def consume(t,lag):
        if t<=0 or t>=.8:
            return 0.
        u=min(1.,(.8-t)/.3)
        contact=min(1.,60.*t)
        return (weight*max(0.,lag)*.5*contact*(1.+contact)*(1.-math.exp(-t/.012))*
                math.exp(-t/.18)*u*u*(3.-2.*u))

    residual=[]
    changed=[]
    for i,(before,after,ref) in enumerate(zip(old,new,fixed)):
        time=(i-first+1)/60.
        on_ground=time-elapsed
        # Cancelling a portion of the upward lag must never carry the
        # camera below its neutral height. Account for the dip separately.
        relief=consume(on_ground,ref[13]-64.)
        expected=dip(time)-dip(on_ground)-relief
        shift=after[13]-before[13]
        residual.append(abs(shift-expected))
        changed.append(shift)
        if abs(after[13]-ref[13]+relief)>2.35:
            raise ValueError("Unexpected vertical motion beyond the compensation")
    if max(residual)>.005 or max(map(abs,changed[:first]+changed[first+50:]))>.001:
        raise ValueError(f"Unexplained camera motion {max(residual)}")

    def metrics(values):
        # Compare world heights. Subtracting the pawn would conceal the
        # large velocity change where downward travel stops.
        y=[r[2]+r[13] for r in values]
        steps=[y[t]-y[t-1] for t in range(first-2,first+12)]
        return dict(contact_step_cm=steps[2],second_cm=steps[3],third_cm=steps[4],
            peak_change_cm_per_frame=max(
            abs(b-a) for a,b in zip(steps,steps[1:])),upward_step_cm=max(0.,max(steps[2:])))

    before,after=metrics(old),metrics(new)
    if not after["contact_step_cm"] < after["second_cm"] < after["third_cm"] < 0.:
        raise ValueError("Expected progressive deceleration on the downhill landing")
    if (after["peak_change_cm_per_frame"]>=before["peak_change_cm_per_frame"] or
            after["upward_step_cm"]>before["upward_step_cm"]+.01):
        raise ValueError("Landing peak or rebound did not improve")
    return dict(digest=scene,landing_frame=first,speed_cm_s=v,previous=before,revised=after,
                max_other_difference=same,peak_vertical_change_cm=max(map(abs,changed)),
                max_model_error_cm=max(residual))


if __name__=="__main__":
    print(json.dumps(analyze(*(Path(arg).read_text(encoding="utf8",errors="replace")
                               for arg in sys.argv[1:])),indent=2))
    print("GAZE_LANDING_REPORT PASS")
