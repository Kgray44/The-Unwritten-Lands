"""RQ04/06 analytic controls. Illuminated air only, no display or scene capture."""
import math


def ramp(a,b,x):
    t=min(1.,max(0.,(x-a)/(b-a)))
    return t*t*(3.-2.*t)


def gain(elevation,forest,rain,wet,day=1.):
    low=ramp(1,7,elevation)*(1-ramp(14,46,elevation))
    clearing=min(1.,max(0.,wet))*(1.-min(1.,max(0.,rain)))
    return 1.+min(1.,max(0.,day))*(1.-ramp(.05,.75,rain))*((.30 if forest else .16)*low+.16*clearing)


def phase(authored,day,rain):
    blend=ramp(.12,.90,day)*(1.-ramp(.15,.80,rain))
    if authored<0. or authored>=.38 or blend==0.:
        return authored
    return .38 if blend==1. else authored+(.38-authored)*blend


def hg(g,angle):
    mu=math.cos(math.radians(angle))
    return (1.-g*g)/(4.*math.pi*(1.+g*g-2.*g*mu)**1.5)


def cloud(base,tau,trial=False):
    """Normalized Beer term, not the integrated cloud shader."""
    strength=max(base,min(.68,1.45*base)) if trial else base
    return math.exp(-tau*strength)


def integrate(elevation,angle,openings,forest=True,rain=0.,wet=0.,day=1.,density=.012,
              falloff=.22,height=0.,pitch=2.,trial=False,n=160):
    # UE5.9 SceneCore converts the first height layer from authored units
    # to inverse cm. VolumetricFog.usf matches the height layer at half density.
    step=4000./n
    up=math.sin(math.radians(pitch))
    transmittance=1.
    direct=0.
    for i in range(n):
        z=height+(i+.5)*step*up
        extinction=.5*density/1000.*2.**(-falloff*z/1000.)
        loss=-math.expm1(-extinction*step)
        if any(lo<=(i+.5)/n<hi for lo,hi in openings):
            direct+=transmittance*loss
        transmittance*=1.-loss
    intensity=gain(elevation,forest,rain,wet,day) if trial else 1.
    return transmittance,direct*intensity*hg(phase(.20,day,rain) if trial else .20,angle)


# Distinct from the aligned 9 degree, dry, 20 degree design case.
HOLDS=(
    ("morning",dict(elevation=6.5,angle=31,density=.0192,falloff=.55,forest=False)),
    ("late wood",dict(elevation=13,angle=27,density=.009,falloff=.2464,pitch=7.)),
    ("clearing",dict(elevation=18,angle=36,rain=.11,wet=.72,density=.013,height=350.)),
    ("midday",dict(elevation=61,angle=70,height=500.)),
    ("side",dict(elevation=15,angle=90)),
    ("rain",dict(elevation=17,angle=45,rain=.58,wet=.85,density=.021,falloff=.28,forest=False)))
GAPS=((.125,.20),(.31,.37),(.52,.69),(.85,.89))


if __name__=="__main__":
    for name,parameters in HOLDS:
        t,a=integrate(**parameters,openings=GAPS)
        _,b=integrate(**parameters,openings=GAPS,trial=True)
        print(name,"direct ratio",round(b/a,4),"40m transmission",round(t,5))
    for tau in (0.,.25,.75,1.5,3.,6.):
        print("optical depth",tau,"cloud key",*(round(cloud(.42,tau,t),4) for t in (False,True)))
