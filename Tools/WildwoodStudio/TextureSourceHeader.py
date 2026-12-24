"""Read authenticated image source headers without decoding/resizing pixels."""
from pathlib import Path
import struct
def image_dimensions(file):
    """Actual image dimensions from PNG IHDR, JPEG SOF or EXR dataWindow."""
    with Path(file).open("rb") as source:
        head=source.read(8)
        if head==b"\x89PNG\r\n\x1a\n":
            length,kind=struct.unpack(">I4s",source.read(8))
            if length!=13 or kind!=b"IHDR":raise ValueError("invalid PNG IHDR")
            w,h=struct.unpack(">II",source.read(8))
        elif head[:2]==b"\xff\xd8":
            # Resolve actual encoded dimensions, not EXIF thumbnail metadata.
            source.seek(2)
            while True:
                b=source.read(1)
                if not b:raise ValueError("JPEG frame dimensions absent")
                if b!=b"\xff":raise ValueError("invalid JPEG marker stream")
                marker=source.read(1)
                while marker==b"\xff":marker=source.read(1)
                if marker in (b"\xda",b"\xd9",b""):raise ValueError("JPEG frame dimensions absent")
                if marker in (b"\x01",*tuple(bytes((i,)) for i in range(0xd0,0xd8))):continue
                length=struct.unpack(">H",source.read(2))[0]
                if length<2:raise ValueError("invalid JPEG segment size")
                if marker[0] in (0xc0,0xc1,0xc2,0xc3,0xc5,0xc6,0xc7,0xc9,0xca,0xcb,0xcd,0xce,0xcf):
                    frame=source.read(5);h,w=struct.unpack_from(">HH",frame,1);break
                source.seek(length-2,1)
        elif head[:4]==b"v/1\x01":
            # Native normal maps are EXR. dataWindow describes actual samples,
            # unlike an optional displayWindow.
            def cstr():
                out=bytearray()
                while len(out)<1024:
                    b=source.read(1)
                    if b==b"\0":return bytes(out)
                    if not b:raise ValueError("truncated EXR header")
                    out.extend(b)
                raise ValueError("oversized EXR key")
            while source.tell()<1024*1024:
                name=cstr()
                if not name:raise ValueError("EXR dataWindow absent")
                typ=cstr();n=struct.unpack("<I",source.read(4))[0]
                if n>1024*1024:raise ValueError("oversized EXR attribute")
                if name==b"dataWindow":
                    if typ!=b"box2i" or n!=16:raise ValueError("invalid EXR dataWindow")
                    x0,y0,x1,y1=struct.unpack("<4i",source.read(16));w,h=x1-x0+1,y1-y0+1;break
                source.seek(n,1)
            else:raise ValueError("oversized EXR header")
        else:raise ValueError("unsupported source texture header")
    if not (0<w<=65536 and 0<h<=65536):raise ValueError("invalid texture dimensions")
    return [w,h]
def provider_texture(source_root,asset,native_name):
    suffix={"T_Diffuse":"diff_2k.jpg","T_Normal":"nor_gl_2k.exr","T_ARM":"arm_2k.png","T_Alpha":"alpha_2k.png"}[native_name]
    source=source_root/asset/"textures"/(asset+"_"+suffix)
    assert source.resolve()==source and source.is_file()
    dims=image_dimensions(source)
    if dims!=[2048,2048]:raise ValueError("provider 2K texture source dimensions disagree "+str((source.name,dims)))
    return source,dims
def registry_dimensions(tags):
    values={str(k):str(v) for k,v in tags.items()}
    # UE UTexture2D::GetAssetRegistryTags emits Dimensions from
    # GetImportedSize() -> Source.GetLogicalSize() for uncooked assets.
    value=values.get("Dimensions")
    if value!="2048x2048":raise ValueError("native source registry Dimensions mismatch "+str(value))
    return [2048,2048]
