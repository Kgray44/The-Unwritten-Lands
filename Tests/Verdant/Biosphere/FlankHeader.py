"""Small in-memory reader regression. No generation, files or renderer."""
from io import BytesIO
from struct import pack
import FlankEyes as F

SPRUCE=0x56334135354C3101
PAIR=0x56334135364C3101
TRIO=0x56334136334C3101
TAGS={SPRUCE:0x5500000000000000,PAIR:0x5601000000000000,TRIO:0x6356010000000000}


def fixture(header,occupancy,ecology,*,text=None,short=False):
    # Signed 64m origin (-1,0). A single synthetic paper birch in the
    # positive central owner of this pair. Range, key and UV phase tested.
    seed=204
    key=(str(seed),"1","2","3",f"{occupancy:x}",f"{ecology if text is None else text:x}",
         "5","6","7","83","3","3","-64","0")
    head=pack("<9Q",header,seed,1,2,3,occupancy,ecology,15,16)
    owners={(seed,x,y):(0,0) for x in range(-5,3) for y in range(-4,4)}
    ident=(seed<<32)|(0x51<<24)|1
    frame=F.np.array([[1,2,3],[1,0,0],[0,1,0],[0,0,1]],float)
    rows={ident:(0,302,2,0,4.25,1,1.,frame)}
    trio=header==TRIO
    owners[seed,-1,0]=(1,int(trio))
    stamp=723<<32
    pose=(-63.,2.,3.,1.,0.)
    plans={ident:(stamp,pose)} if trio else {}
    body=b""
    if trio:
        body=pack("<QQII5d",ident,stamp,3,3,*pose)
        body+=b"".join(pack("<5f",x,y,0.,6.5,.25) for x,y in ((0.,0.),(1.,0.),(0.,1.)))
        body+=pack("<3H",0,1,2)
    wire=head+body+pack("<3Q",0,int(trio),int(trio))
    return F.Meshes(BytesIO(wire[:-1] if short else wire),key,rows,plans,owners)


def exercise():
    accepted=refused=0
    def refuse(*args,**kwargs):
        nonlocal refused
        try:
            fixture(*args,**kwargs)
        except (AssertionError,F.struct.error):
            refused+=1
            return
        raise AssertionError("mixed ticket accepted")
    for rev in (1,2,3):
        base=0xdead0003|(rev<<32)
        for header,tag in TAGS.items():
            ecology=base^tag
            for occupancy in (4,0xdead0002,0x6356000000000021):
                meshes=fixture(header,occupancy,ecology)
                assert meshes.birch==(header==TRIO) and meshes.maples==(header!=SPRUCE)
                if meshes.birch:
                    points,uv,group=meshes.get(next(iter(meshes.offsets)))
                    assert group==3 and points[0,1,0]==.01
                    assert F.np.allclose(uv[:,:,1],.25+(723/1024.-.5)/5.6)
                else:
                    assert not meshes.offsets
                accepted+=1
                wrong=TAGS[PAIR if meshes.birch else TRIO]^base
                refuse(header,occupancy,wrong)
                refuse(header,occupancy,ecology,text=ecology^1)
                refuse(header,occupancy,ecology,short=True)
    assert fixture(TRIO,4,0x6356000000000021).birch
    print("header controls",accepted,"negative controls",refused,"miniature PASS")


if __name__=="__main__":
    exercise()
