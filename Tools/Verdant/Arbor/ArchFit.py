"""V08 trial 3303. The chamber's low +Y strand alone changes.
Overturn follows 3302, Undercut follows A33. No importer or body.
"""
import OverturnFit as fit

wood=fit.control
REVISION=3303
# form, isolated package name, lip in host cm, vertex/channel/index signatures
HOSTS={
    "Overturn":(451,"SM_Blowdown_OverturnRib",(-26.,99.,0.),(
        "0fbb0bec85d505b86db2b0946bb0b5f1f8171f58eb9b36c69b6d88b5ba8f3c5c",
        "d43a31717295bfbcd9731bc3e38ecfabaf1a2911c3ae577d8d19d17663819afa",
        "3a2dabaf352e200a0d888e2eceb9f0bdd602c6450e5fbe41f489d711ff495d02",
        "09949532a1889cdd06dd0140708467d7b81b432c85b72f83b47f10621900be06")),
    "Undercut":(454,"SM_Blowdown_UndercutRib",(0.,0.,0.),(
        "d6e02ad2bed0821fde56ac1c3aa30453586abdec0b1f1d60c49daf3f87ff70dd",
        "bdae07e9005950ca20c917778311628aba5b8e786198ee2fa2c8786074e53904",
        "792229cc3442ef2a7de49a6d40576450963316505488181bff026f065dd23ebb",
        "7cc609ffc7e85eb1c91993ed1554bbf654897132ad0a13e975ebe498e25bada7"))
}


def _rib(lip,lod,elbows):
    m=wood.Mesh()
    path=[wood.add(lip,p) for p in ((5.,39.,9.),*elbows,(80.,38.,11.))]
    wood.stem(m,path,[3.6,5.2,6.7,8.2],(12,8,6,5)[lod],wood.wood(0.,1.),19,tag=0)
    return m


def model(name,lod):
    if name not in HOSTS or type(lod) is not int or lod not in range(4):
        raise ValueError("Only the two V08 chamber hosts have a revised rib")
    code,_,lip,receipt=HOSTS[name]
    m=(fit if code==451 else wood).model(name,lod)
    old=_rib(lip,lod,((31.,41.,26.),(61.,45.,19.)))
    new=_rib(lip,lod,((31.,41.,23.),(61.,42.,15.)))
    start=m.points.index(old.points[0])
    span=slice(start,start+len(old.points))
    if old.faces!=new.faces or old.uv1!=new.uv1:
        raise ValueError("Rib topology or bark tags changed")
    for field in ("points","normals","colors"):
        data=getattr(m,field)
        if data[span]!=getattr(old,field):
            raise ValueError("Unrecognized host strand")
        data[span]=getattr(new,field)
    if fit.signature(m)!=receipt[lod]:
        raise ValueError("Unexpected V08 mesh or material channels")
    return m
