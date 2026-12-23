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
