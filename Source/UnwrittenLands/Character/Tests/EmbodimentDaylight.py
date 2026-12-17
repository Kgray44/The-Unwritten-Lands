"""Read-only review of matched 1014x550 native Golden Coast inspections.

Requires Pillow. Report display-code values, not physical reflectance.
The crops are fixed to this lens and route. Wind, highlights and the
performer's idle movement can still shift features between exposures.
"""
import argparse
from pathlib import Path
from statistics import median, quantiles

from PIL import Image

from EmbodimentWeatherGlass import read, require


# Index, crop in inspection pixels. Stay clear of the swinging hem,
# overhanging trees, embroidery margins and the line of the neck.
PANELS = {
    "russet": (1,(440,300,525,363)),
    "sunlit crown": (2,(385,110,505,235)),
    "rear collar": (2,(399,370,521,422)),
    "back wool": (3,(410,150,520,270)),
    "gold edging": (3,(415,87,565,124)),
    "background": (3,(6,376,203,523)),
}


def measure(frame,box):
    with Image.open(Path("Local")/frame["src"]) as picture:
        require(picture.size==(1014,550) and picture.mode in ("RGB","RGBA"),"Unexpected camera size or format")
        x0,y0,x1,y1 = box
        pixels = picture.load()
        codes = [.2126*r+.7152*g+.0722*b for y in range(y0,y1)
                 for x in range(x0,x1) for r,g,b in [pixels[x,y][:3]]]
    p = quantiles(codes,n=10,method="inclusive")
    return median(codes),p[8]-p[0]


def check(log):
    shots = read(log)
    result = {}
    for name,(i,box) in PANELS.items():
        d,a = measure(shots[i],box)
        w,b = measure(shots[i+5],box)
        require(d>0. and a>0.,"Empty dry crop")
        result[name] = w/d,b
        print(f"{name:15} dry {d:6.2f} wet {w:6.2f} change {100*(w/d-1.):+6.2f}%"
              f"   10th to 90th spread {a:5.2f} to {b:5.2f}")
    require(abs(result["background"][0]-1.)<.08,"Background shifted. Review light and camera")
    for name in ("sunlit crown","back wool","russet"):
        require(result[name][0]<.90,"Review weak sunlight or material contrast in "+name)
    require(result["gold edging"][1]>12. and result["sunlit crown"][1]>20.,"Lost braid or lock detail")
    print("EMBODY_DAYLIGHT PASS matched screen samples")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    check(parser.parse_args().log)
