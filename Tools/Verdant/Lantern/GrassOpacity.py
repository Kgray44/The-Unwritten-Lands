"""Audit exact licensed grass source without reading or writing Unreal assets."""
from hashlib import sha256
from pathlib import Path
import json
GLTF_SHA='aed63929a83fb694e6884e3a5c0fdb962ab8cf9153830247c8201a482ff02664'
COLOR_SHA='f768aa68daf14f37a92dd96621628a5252b169f4d94b4d1cc830d62cd3ac9e68'
SOURCE='/Game/Foundry/Scans/Grass/grass_medium_01_2k/Materials/grass_medium_01'
DERIVED='/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque'
CATEGORIES=['POSITION','NORMAL','TEXCOORD_0']

def jpeg_components(data):
    """JPEG SOF sample component count, rejecting unsupported/truncated data."""
    if data[:2]!=b'\xff\xd8':raise ValueError('Not JPEG')
    i=2
    while i<len(data):
        if data[i]!=255:raise ValueError('Invalid JPEG marker')
        while i<len(data) and data[i]==255:i+=1
        if i>=len(data):break
        marker=data[i];i+=1
        if marker in (0xc0,0xc1,0xc2,0xc3):
            if i+7>=len(data):raise ValueError('Truncated JPEG SOF')
            return data[i+7]
        if marker in (0xda,0xd9) or i+2>len(data):break
        length=int.from_bytes(data[i:i+2],'big')
        if length<2 or i+length>len(data):raise ValueError('Truncated JPEG segment')
        i+=length
    raise ValueError('Missing JPEG source component proof')

def material_alpha_proof(document,image_bytes):
    if document.get('extensionsUsed') or document.get('extensionsRequired') or document.get('extensions'):
        raise ValueError('Unreviewed glTF extensions')
    materials=document['materials'];assert len(materials)==1
    material=materials[0];pbr=material['pbrMetallicRoughness']
    if (material.get('name')!='grass_medium_01' or material.get('alphaMode')!='BLEND' or material.get('doubleSided') is not True
            or material.get('extensions') or pbr.get('metallicFactor')!=0 or pbr.get('extensions')):
        raise ValueError('Unexpected source grass material')
    factor=pbr.get('baseColorFactor',[1.,1.,1.,1.])
    if len(factor)!=4 or factor[-1]!=1.:raise ValueError('Nonopaque base color factor')
    base=document['textures'][pbr['baseColorTexture']['index']];image=document['images'][base['source']]
    if (image.get('mimeType')!='image/jpeg' or image.get('uri')!='textures/grass_medium_01_diff_2k.jpg'
            or jpeg_components(image_bytes)!=3):raise ValueError('Source base color does not prove RGB-only JPEG')
    primitives=[p for m in document['meshes'] for p in m['primitives']]
    if len(primitives)!=17 or any(set(p['attributes'])!=set(CATEGORIES) or p.get('material',0)!=0 or p.get('extensions') for p in primitives):
        raise ValueError('Unexpected grass mesh vertex color/primitive source')
    return {'mesh_primitives':17,'vertex_attributes':sorted(CATEGORIES),'alpha_mode':'BLEND','source_alpha':1.,
            'base_color_jpeg_components':3,'metallic_factor':0.,'double_sided':True,'new_blend_mode':'OPAQUE'}

def inspect(root):
    root=Path(root).resolve();gltf=root/'grass_medium_01_2k.gltf';color=root/'textures/grass_medium_01_diff_2k.jpg'
    for p in (gltf,color):
        if not p.resolve().is_relative_to(root):raise ValueError('Source path escape')
    geometry=gltf.read_bytes();image=color.read_bytes()
    if sha256(geometry).hexdigest()!=GLTF_SHA or sha256(image).hexdigest()!=COLOR_SHA:raise ValueError('Unreviewed source bytes')
    return {**material_alpha_proof(json.loads(geometry),image),'gltf_sha256':GLTF_SHA,'base_color_sha256':COLOR_SHA}


def prove_tga_alpha(data):
    """A native 32-bit explicit-alpha TGA only; reject discarded/unknown alpha."""
    import struct
    assert len(data)>=18
    ident, cmap, kind=data[:3]
    width,height=struct.unpack_from('<HH',data,12)
    bits,desc=data[16:18]
    assert cmap==0 and kind in (2,10) and bits==32 and desc&15==8 and width>0 and height>0, (
        'Native texture export does not preserve 8-bit alpha',kind,bits,desc,width,height)
    pos=18+ident;total=width*height;values=bytearray()
    if kind==2:
        assert len(data)>=pos+total*4
        values.extend(data[pos+3:pos+total*4:4])
    else:
        while len(values)<total:
            assert pos<len(data)
            packet=data[pos];pos+=1;n=(packet&127)+1
            assert len(values)+n<=total
            if packet&128:
                assert pos+4<=len(data)
                values.extend([data[pos+3]]*n);pos+=4
            else:
                assert pos+n*4<=len(data)
                values.extend(data[pos+3:pos+n*4:4]);pos+=n*4
    assert len(values)==total
    return {'width':width,'height':height,'pixels':total,'minimum':min(values),'maximum':max(values),'explicit_alpha_bits':8}

def prove_png_alpha(data):
    """Decode each sample of native explicit RGBA8 PNG, with strict CRC/filters."""
    import struct,zlib
    assert data[:8]==b'\x89PNG\r\n\x1a\n'
    pos=8;header=None;blocks=[];ended=False
    while pos+12<=len(data):
        n=struct.unpack_from('>I',data,pos)[0];kind=data[pos+4:pos+8];end=pos+8+n
        assert end+4<=len(data)
        chunk=data[pos+8:end]
        assert (zlib.crc32(kind+chunk)&0xffffffff)==struct.unpack_from('>I',data,end)[0]
        pos=end+4
        if kind==b'IHDR':
            assert header is None and n==13
            header=struct.unpack('>IIBBBBB',chunk)
        elif kind==b'IDAT':blocks.append(chunk)
        elif kind==b'IEND':ended=True;break
    assert ended and pos==len(data) and header and blocks
    width,height,depth,ctype,compress,filt,interlace=header
    assert (depth,ctype,compress,filt,interlace)==(8,6,0,0,0) and 0<width<=8192 and 0<height<=8192,header
    stride=width*4;raw=zlib.decompress(b''.join(blocks));assert len(raw)==height*(stride+1)
    # PNG filters operate on individual channels. Decode only alpha, still
    # exactly traversing every source pixel; no color-space approximation.
    prior=bytearray(width);lo=255;hi=0
    def paeth(a,b,c):
        p=a+b-c;pa=abs(p-a);pb=abs(p-b);pc=abs(p-c)
        return a if pa<=pb and pa<=pc else (b if pb<=pc else c)
    for y in range(height):
        pos=y*(stride+1);f=raw[pos];a=bytearray(raw[pos+4:pos+1+stride:4]);assert len(a)==width and f<=4
        if f:
            for x in range(width):
                left=a[x-1] if x else 0;up=prior[x];ul=prior[x-1] if x else 0
                pred=left if f==1 else up if f==2 else (left+up)//2 if f==3 else paeth(left,up,ul)
                a[x]=(a[x]+pred)&255
        lo=min(lo,min(a));hi=max(hi,max(a));prior=a
    return {'width':width,'height':height,'pixels':width*height,'minimum':lo,'maximum':hi,'explicit_alpha_bits':8}