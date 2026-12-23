import copy,unittest
from GrassOpacity import material_alpha_proof,jpeg_components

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

if __name__=='__main__':unittest.main()
