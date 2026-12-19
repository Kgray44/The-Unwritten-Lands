"""Emit the small, portable asset table to stdout. Never write into the game checkout."""
import math
import Birch
import Rooted
import StandMaple

# Code ranges are assigned, not derived from iteration or a random stream.
RECIPES = {
    101:(Rooted,"Spire"), 102:(Rooted,"Gale"), 103:(Rooted,"Break"),
    201:(StandMaple,"Whip"), 202:(StandMaple,"Vault"), 203:(StandMaple,"Reach"),
    204:(StandMaple,"Elder"), 205:(StandMaple,"Windfall"),
    301:(Birch,"Switch"), 302:(Birch,"Lantern"), 303:(Birch,"Coppice"),
}


def traits(code):
    if code<200:
        return ("RedSpruceD","RedSpruceC","CoastSpruceV1","Arbor-A1-Original",3)
    if code<300:
        wind = ("CoastMapleStandV1" if code in (202,203) else
                "RigidWoodV1" if code==205 else "CoastMapleV1")
        return ("SugarMaple","SugarMaple",wind,"Arbor-A2-Original",1)
    return ("PaperBirch","PaperBirch","CoastBirchV1","Arbor-A3-Original",1)


def array(items):
    return "{"+",".join(str(x) for x in items)+"}"


def row(code,tiers):
    recipe,name = RECIPES[code]
    h = recipe.HABITS[name]
    mesh,material,wind,licence,revision = traits(code)
    compliance = h.stiffness if recipe is Rooted else h.compliance
    xyz = list(zip(*(p for m in tiers for p in m.points)))
    low = array(math.floor(min(a)-pad) for a,pad in zip(xyz,recipe.PADDING))
    high = array(math.ceil(max(a)+pad) for a,pad in zip(xyz,recipe.PADDING))
    sizes = array(recipe.SIZES)
    tris = array(len(m.faces) for m in tiers)
    return (f'    {{{code},{revision},"{name}","{mesh}","{material}","{wind}","{licence}",\n'
            f'     {compliance},{low},{high},{sizes},{tris}}},')


def table():
    lines = []
    for code,(recipe,name) in RECIPES.items():
        tiers = [recipe.model(name,k) for k in range(4)]
        lines.append(row(code,tiers))
    return "\n".join(lines)


if __name__=="__main__":
    print(table())
