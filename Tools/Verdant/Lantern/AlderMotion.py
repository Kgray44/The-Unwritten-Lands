"""Root-anchored progressive deformation policy for actual BlackAlder mesh art.
This is a portable reference and proposed graph implementation, not native
shader/mesh verification. The authored SimpleWind graph supplies source
offset and branch mask; no invented texture or alternative geometry.
"""
from math import sin,cos,pi,sqrt

def clamp(v,a=0.,b=1.):return max(a,min(b,v))
def smooth(a,b,x):
    x=clamp((x-a)/(b-a));return x*x*(3.-2.*x)

def controls(local_z,bottom,height,radial_fraction,source_branch_mask,wind_ratio):
    """Weights for original source WPO and independent crown/twig flutter."""
    assert height>0
    z=clamp((local_z-bottom)/height)
    root=smooth(.025,.16,z)
    bend=root*z*z
    # Fine motion only on authored branch/leaf channel, away from root.
    crown=smooth(.14,.42,z)*smooth(.08,.35,radial_fraction)*clamp(source_branch_mask)
    energy=clamp(wind_ratio,0.,2.)/2.
    return bend,crown*sqrt(energy)

def offset(local_position,bottom,height,radius,source_branch_mask,wind_ratio,
           source_wpo,direction,time,seed):
    x,y,z=local_position
    bend,flutter=controls(z,bottom,height,sqrt(x*x+y*y)/max(1.,radius),source_branch_mask,wind_ratio)
    if wind_ratio<=0:return (0.,0.,0.)
    # Spatial phase is continuous along branches, with different crown sides
    # and neighboring mesh instances never moving as a single rigid object.
    phase=2.*pi*(.77*time+.15*x/max(1.,radius)+.19*y/max(1.,radius)+seed)
    flex=height*.0011*flutter*sin(phase)
    flutter_normal=height*.0008*flutter*sin(phase*1.37+.7)
    return (bend*source_wpo[0]+flex*direction[0]-flutter_normal*direction[1],
            bend*source_wpo[1]+flex*direction[1]+flutter_normal*direction[0],
            bend*source_wpo[2]+height*.0005*flutter*cos(phase))
