"""Private broadened natural walking diagnostic for existing Windows 255.

No synthetic sole call or generated object. Existing surveyed site selection
starts each segment; held real movement then traverses a broad area.
Does not replace the exact-package qualification route or grant publication.
"""
from __future__ import annotations
import argparse

def route(weather):
    if weather not in ("dry","wet"):raise ValueError("Invalid weather")
    # Same protected BookRoute menu and actual shared rain setting used by 255.
    events=[(205,"Genesis.BookRoute LanternValleys"),(410,"Genesis.BookRoute LanternTwin"),
            (700,"Genesis.BookRoute LanternResume"),(1100,"Genesis.BookRoute LanternSiteDense"),
            (1120,"Genesis.BookRoute LanternGround"+weather.title())]
    # Survey starts are existing real game stations, never placed debris.
    # 4 additional sites and independent directions increase actual coverage.
    legs=[(1440,"W",350),(1820,"A",280),(2130,"S",280),
          (2510,"W",320),(2860,"D",260),(3240,"W",320),(3590,"A",260),
          (3980,"W",320),(4330,"D",260),(4700,"W",300),(5030,"A",260)]
    events += [(2460,"Genesis.BookRoute LanternSiteBend"),(3190,"Genesis.BookRoute LanternSiteEdge"),
               (3930,"Genesis.BookRoute LanternSiteOfftrail"),(4650,"Genesis.BookRoute LanternSiteClearing")]
    events += [(at,f"Input.{sign}key {key}") for start,key,duration in legs
               for at,sign in ((start,"+"),(start+duration,"-"))]
    events += [(5350,"Shot")]
    order=sorted(events)
    if len({f for f,c in order})!=len(order):raise ValueError("Overlapping native command frame")
    return ",".join(f"{f}:{cmd}" for f,cmd in order)

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("weather",choices=["dry","wet"])
    print(route(p.parse_args().weather))
