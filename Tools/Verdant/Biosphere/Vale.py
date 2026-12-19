"""Fresh Vale understory library. Original mesh definitions, no placement."""
from dataclasses import dataclass
from ValeGeometry import Mesh
from ValeFern import fern
from ValeFlowers import flower
from ValeGrass import grass

ROOT = "/Game/UnwrittenLands/Verdant/Biosphere"
MATERIAL = "/Game/UnwrittenLands/Landscape/M_HerbWind"
SIZES = [1., .135, .053, .018]
FAMILIES = {1: flower, 2: grass, 3: fern}


@dataclass(frozen=True)
class Habit:
    seed: int
    stem_class: int
    style: str
    habitat: str
    height: float
    reach: float
    count: int
    green: tuple
    flower: tuple = (0., 0., 0.)
    heads: int = 0
    wind: float = 0.


# Lengths are shape controls in cm. Use the audited tier union for bounds.
# Names and pigment describe fictional local forms, not taxonomic claims.
HABITS = {
    "SpringVase": Habit(78011, 3, "vase", "sheltered moist duff", 52, 34, 8, (.083, .202, .041)),
    "HollowVase": Habit(78037, 3, "vase", "stream terrace", 39, 40, 6, (.098, .171, .037)),
    "CopperCurl": Habit(78103, 3, "ledge", "mossy rock pocket", 24, 23, 7, (.162, .194, .046)),
    "ForkedFan": Habit(78167, 3, "fan", "shaded seep", 33, 23, 5, (.098, .222, .062)),
    "HoneyRay": Habit(78311, 1, "sun", "sunlit meadow", 38, 12, 3, (.061, .143, .031), (.87, .432, .033)),
    "AmberRay": Habit(78323, 1, "sun", "meadow margin", 29, 10, 2, (.088, .14, .026), (.76, .23, .014)),
    "MistBell": Habit(78347, 1, "bell", "open glade", 31, 11, 4, (.051, .143, .045), (.119, .102, .54)),
    "TideBell": Habit(78353, 1, "bell", "sheltered shore turf", 21, 8, 3, (.089, .177, .068), (.17, .27, .62)),
    "VioletSpire": Habit(78371, 1, "spire", "bright bank above flood line", 57, 13, 2, (.044, .16, .065), (.18, .076, .39)),
    "SnowStar": Habit(78401, 1, "star", "sunny alpine hollow", 9, 5, 5, (.089, .132, .021), (.74, .706, .625)),
    "SilverAir": Habit(78511, 2, "air", "fresh meadow", 51, 16, 19, (.109, .171, .027), (.46, .345, .144), 3, 3.1),
    "AutumnAir": Habit(78517, 2, "air", "dry meadow", 43, 18, 14, (.176, .149, .041), (.49, .258, .091), 2, 6.3),
    "SeaComb": Habit(78539, 2, "coast", "stable sand above spray", 44, 15, 15, (.075, .182, .138), (.406, .306, .119), 3, 10.8),
    "PaleComb": Habit(78541, 2, "coast", "exposed strand", 32, 12, 12, (.157, .209, .087), (.51, .37, .171), 1, 12.6),
    "BronzeDrop": Habit(78553, 2, "bank", "wet riparian margin", 46, 23, 17, (.068, .161, .028), (.202, .083, .017), 2, 2.5),
    "GreenDrop": Habit(78557, 2, "bank", "seep and backwater", 36, 19, 13, (.127, .221, .042), (.237, .18, .034), 1, 1.6),
    "HillTuft": Habit(78569, 2, "tuft", "short ridge turf", 14, 9, 16, (.128, .176, .048), wind=3.6),
    "LowTuft": Habit(78583, 2, "tuft", "mixed glade floor", 12, 8, 12, (.062, .133, .027), wind=1.6),
}


def path(name):
    if name not in HABITS:
        raise KeyError(name)
    return ROOT+"/SM_Vale_"+name


def model(name, lod):
    if type(lod) is not int or not 0 <= lod < len(SIZES):
        raise ValueError("Vale LOD")
    h = HABITS[name]
    m = Mesh(lod)
    FAMILIES[h.stem_class](m, h)
    return m
