import copy,unittest
from GrassOpacity import material_alpha_proof,jpeg_components,prove_tga_alpha,prove_png_alpha

class GrassOpacityTests(unittest.TestCase):
    def setUp(self):
        self.j={'materials':[{'name':'grass_medium_01','alphaMode':'BLEND','doubleSided':True,'pbrMetallicRoughness':{'baseColorTexture':{'index':0},'metallicFactor':0}}],
                'textures':[{'source':0}], 'images':[{'mimeType':'image/jpeg','uri':'textures/grass_medium_01_diff_2k.jpg'}],
                'meshes':[{'primitives':[{'attributes':{'POSITION':0,'NORMAL':1,'TEXCOORD_0':2},'material':0}]} for _ in range(17)]}
        self.jpeg=b'\xff\xd8\xff\xc0\x00\x11\x08\x00\xaa\x00\xaa\x03'+bytes(9)
    def test_actual_semantic_decision(self):
        self.assertEqual(jpeg_components(self.jpeg),3)
        self.assertEqual(material_alpha_proof(self.j,self.jpeg)['source_alpha'],1.)
    def test_vertex_alpha_factor_extensions_or_non_rgb_rejected(self):
        for change in ('color','factor','extension','mime','material','count','metallic'):
            bad=copy.deepcopy(self.j)
            if change=='color':bad['meshes'][0]['primitives'][0]['attributes']['COLOR_0']=3
            elif change=='factor':bad['materials'][0]['pbrMetallicRoughness']['baseColorFactor']=[1,1,1,.7]
            elif change=='extension':bad['extensionsUsed']=['KHR_materials_transmission']
            elif change=='mime':bad['images'][0]['mimeType']='image/png'
            elif change=='material':bad['meshes'][0]['primitives'][0]['material']=1
            elif change=='count':bad['meshes'].pop()
            elif change=='metallic':bad['materials'][0]['pbrMetallicRoughness']['metallicFactor']=1
            with self.assertRaises(ValueError):material_alpha_proof(bad,self.jpeg)
        with self.assertRaises(ValueError):material_alpha_proof(self.j,self.jpeg[:11]+b'\x04'+self.jpeg[12:])
    def test_invalid_jpeg_rejected(self):
        with self.assertRaises(ValueError):jpeg_components(b'not jpeg')
        with self.assertRaises(ValueError):jpeg_components(self.jpeg[:6])

    def test_native_tga_alpha_must_be_explicit_and_opaque(self):
        import struct
        def header(type=2,bits=32,desc=8):
            return struct.pack('<BBBHHBHHHHBB',0,0,type,0,0,0,0,0,2,1,bits,desc)
        pixel=bytes((1,2,3,255))
        self.assertEqual(prove_tga_alpha(header()+pixel*2)['minimum'],255)
        self.assertEqual(prove_tga_alpha(header()+pixel+bytes((1,2,3,5)))['minimum'],5)
        self.assertEqual(prove_tga_alpha(header(type=10)+bytes((129,))+pixel)['pixels'],2)
        for bad in (header(bits=24)+bytes(6),header(desc=0)+pixel*2,header()+pixel):
            with self.assertRaises(AssertionError):prove_tga_alpha(bad)
    def test_native_png_explicit_rgba_decodes_filters(self):
        import struct,zlib
        def png(rows,ctype=6):
            def chunk(kind,payload):
                return struct.pack('>I',len(payload))+kind+payload+struct.pack('>I',zlib.crc32(kind+payload)&0xffffffff)
            return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',2,len(rows),8,ctype,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(rows)))+chunk(b'IEND',b'')
        opaque=bytes([0,0,0,0,255,0,0,0,255])
        sub=bytes([1,0,0,0,255,0,0,0,0])
        up=bytes([2,0,0,0,0,0,0,0,0])
        average=bytes([3,0,0,0,128,0,0,0,0])
        paeth=bytes([4,0,0,0,0,0,0,0,0])
        self.assertEqual(prove_png_alpha(png([opaque,sub,up,average,paeth]))['minimum'],255)
        transparent=bytes([0,0,0,0,255,0,0,0,15])
        self.assertEqual(prove_png_alpha(png([transparent]))['minimum'],15)
        with self.assertRaises(AssertionError):prove_png_alpha(png([opaque],ctype=2))
        with self.assertRaises(AssertionError):prove_png_alpha(png([opaque])[:-1])
    def test_native_author_scripts_parse(self):
        import ast
        from pathlib import Path
        root=Path(__file__).resolve().parent
        for n in ('RuntimeGrassOpaque.py','GrassOpacity.py','GrassVibrancyContinue.py','InspectTreeColorGraph.py','GrassColorGraphContinue.py','RuntimeGroundVibrancy.py','VibrancyPrepare.py'):
            ast.parse((root/n).read_text(encoding='utf-8-sig'),filename=n)
if __name__=='__main__':unittest.main()
