"""Inspect temporal excursions in the registered 24 Hz Forest eye movie pair."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image
from ForestRead import journey


def audit(root):
    timeline=journey(root,["MovieFixed","MovieAuto"])
    for key,t in timeline.items():
        folder=root/"Tests"/("BookRoute-Height179"+key)/"Saved/Screenshots/WindowsEditor"
        for a,b in [(1086,1224),(1344,1440),(1446,1480),(1481,1509),(1510,1550),(1660,1707)]:
            metrics=[]
            for i in range(a,b+1):
                with Image.open(folder/f"ScreenShot{i-928:05d}.png") as image:
                    y=np.asarray(image.convert("L"))
                floor=y[525:825,500:1025]
                metrics.append([t[i-928][0],np.log2(t[i-928][1]),floor.mean(),
                    (floor<10).mean()*100,(y==255).mean()*100,(y>=235).mean()*100])
            # Absolute changes include motion, foliage, noise and lighting.
            # The two stationary intervals still have moving sunlit grass.
            delta=np.diff(metrics,axis=0)
            bounds=np.round([np.min(metrics,axis=0),np.max(metrics,axis=0),
                             np.max(np.abs(delta),axis=0),np.sum(np.abs(delta),axis=0)],4)
            print(key,a,b,"EV, log2(gain), path, dark%, white%, bright%",bounds.tolist())


if __name__=="__main__":
    audit(Path(sys.argv[1]))
