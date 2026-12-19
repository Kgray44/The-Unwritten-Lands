"""One sugar maple master for the valley set, including both unchanged A2G forms."""
import GroveMaple
import Maple
from Maple import ROOT, SIZES, PADDING

HABITS = {
    "Whip": Maple.HABITS["Whip"],
    **GroveMaple.HABITS,
    "Elder": Maple.HABITS["Elder"],
    "Windfall": Maple.HABITS["Windfall"]
}


def model(name,lod):
    if name not in HABITS:
        raise ValueError("not a valley maple")
    return (GroveMaple if name in GroveMaple.HABITS else Maple).model(name,lod)


def lock(name):
    return GroveMaple.LOCK if name in GroveMaple.HABITS else 215.
