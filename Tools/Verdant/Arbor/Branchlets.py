"""Generate two original spruce sprays as packed linear RGBA data for UE.

R = light catch, G = woody axis, B = needle slope, A = fractional coverage.
No images or scan inputs. TGA is an intermediate in the private authoring project.
"""
import math
import struct
from random import Random

SIZE = 1024
NAME = "T_RedSpruce_Shoots"


def build():
    # One metre is roughly 1600 texels. Clear texels carry a neutral normal.
    data = bytearray((128,0,152,0))*(SIZE*SIZE)

    def line(x,y,u,v,radius,value,bark,slope):
        dx,dy = u-x,v-y
        length = math.hypot(dx,dy)
        if length<.05:
            return
        ax,ay = dx/length,dy/length
        # March the length, then rasterize across the taper. Alpha measures
        # distance to the centre line. A single common origin joins each fork.
        for j in range(math.ceil(length*1.4)+1):
            t = min(1.,j/(1.4*length))
            width = radius*(1.-(.43 if bark else .88)*t)
            cx,cy = x+t*dx,y+t*dy
            span = math.ceil(width+.62)
            for k in range(-span,span+1):
                px,py = round(cx-k*ay),round(cy+k*ax)
                if not (variant*512+12<=px<variant*512+500 and 0<=py<SIZE-8):
                    continue
                d = (py-y)*ax-(px-x)*ay
                alpha = min(255,round(255*(width+.64-abs(d))))
                index = 4*(py*SIZE+px)
                if alpha<=0 or alpha<data[index+3]:
                    continue
                data[index] = max(0,min(255,int(slope+d*40)))
                data[index+1] = bark
                data[index+2] = min(255,int(value*(.8+.27*t)))
                data[index+3] = alpha

    for variant in (0,1):
        r = Random(13479+variant*371).uniform
        origin = 256.+512*variant

        def shoot(x,y,u,v,thickness):
            length = math.hypot(u-x,v-y)
            heading = math.atan2(v-y,u-x)
            for i in range(int(length*.79)):
                t = (i+.5)/(length*.79)
                a = heading+(-1 if i%2 else 1)*r(.48,1.56)
                size = r(13.,29.)*(1-.32*t**4)
                px,py = x+(u-x)*t,y+(v-y)*t
                line(px,py,px+math.cos(a)*size,py+math.sin(a)*size,
                     r(1.04,2.02),r(109,241),0,r(64,192))
            line(x,y,u,v,thickness,144,212,121)

        for j in range(22):
            t = .04+.84*(j+r(.06,.8))/22
            sign = (-1 if j%2 else 1)
            span = r(135.,211.)*(1-.6*t**3)
            y = 16+970*t
            dy = min(r(.46,1.23)*span,974-y)
            u,v = origin+sign*span,y+dy
            # Unequal tertiary shoots, some suppressed on the shaded side.
            for k in range(4):
                f = .29+.17*k
                px,py = origin+sign*span*f,y+dy*f
                delta = r(.13,.45)*span
                angle = math.atan2(dy,span)+(1 if k%2 else -1)*r(.52,1.03)
                shoot(px,py,px+sign*math.cos(angle)*delta,min(986.,py+math.sin(angle)*delta),2.35)
            shoot(origin,y,u,v,3.3)
        shoot(origin,0.,origin,997.,5.3)
    return data


def write(path):
    pixels = build()
    header = struct.pack("<BBBHHBHHHHBB",0,0,2,0,0,0,0,0,SIZE,SIZE,32,40)
    with path.open("xb") as file:
        file.write(header)
        file.write(pixels)
