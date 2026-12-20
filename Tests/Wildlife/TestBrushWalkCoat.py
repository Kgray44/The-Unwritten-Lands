"""Evaluate the exact proposed graph over source colours, without UE or writes."""
import json
from pathlib import Path
import runpy
import struct

coat = runpy.run_path(str(Path(__file__).with_name('BrushWalkCoat.py')))
require = coat['require']


def evaluate(color,normal_dot_eye):
    seen = []
    def op(kind,x,y,**pins):
        seen.append(kind)
        def read(name):
            src = pins[name]
            if isinstance(src,tuple):
                require(src[1]=='R','only red')
                return src[0][0]
            return src
        if kind=='VertexColor':
            return list(color[:3])
        if kind=='Fresnel':
            f = pins['base_reflect_fraction']
            return f+(1.-f)*(1.-normal_dot_eye)**pins['exponent']
        if kind=='ScalarParameter':
            return pins['default_value']
        if kind=='Saturate':
            v = read('Input')
            return [min(1.,max(0.,x)) for x in v] if isinstance(v,list) else min(1.,max(0.,v))
        a,b = read('A'),read('B')
        if kind=='Subtract':
            return a-b
        if kind=='Multiply':
            return [x*b for x in a] if isinstance(a,list) else a*b
        if kind=='Add':
            return [x+y for x,y in zip(a,b)]
        require(kind=='LinearInterpolate','unknown op')
        return a+(b-a)*read('Alpha')
    props = coat['graph'](op)
    require(set(props)=={'MP_BASE_COLOR','MP_ROUGHNESS'} and len(seen)==16,'graph')
    return props['MP_BASE_COLOR'],props['MP_ROUGHNESS']


def test():
    field=coat['field']
    raw=field['motion']['study']()
    field['review']['checked'](field['LABEL'],raw)
    n = int.from_bytes(raw[12:16],'little')
    doc = json.loads(raw[20:20+n])
    idx = doc['meshes'][0]['primitives'][0]['attributes']['COLOR_0']
    attr = doc['accessors'][idx]
    view = doc['bufferViews'][attr['bufferView']]
    start = 28+n+view['byteOffset']
    colors = list(struct.iter_unpack('<4f',raw[start:start+view['byteLength']]))
    require(len(colors)==1660==attr['count'],'body')
    m = runpy.run_path(str(Path(__file__).with_name('BrushBody.py')))['build']()
    wet = [i for i,(_,pigment,_) in enumerate(m.points) if pigment in (0x261E1D,0x2A201A)]
    require(wet and all(colors[i][3]==1. for i in range(len(colors))),'opaque source')
    count = 0
    for i,c in enumerate(colors):
        near = i in wet
        expected = .26 if near else .81
        count += int(near)
        require(abs(evaluate(c,1.)[1]-expected)<1.e-6,'incorrect wet boundary')
    # Unseen 8-bit linear encodings and grazing angles, not the design colours.
    unique = {tuple(round(x*255)/255 for x in c) for c in colors}
    cases = 0
    for c in unique:
        wet = c[0]<.05
        for dot in (.0,.07,.233,.51,.888,1.):
            base,r = evaluate(c,dot)
            require(abs(r-(.26 if wet else .81))<1.e-6,'8-bit mask change')
            require(all(abs(a-b*(1. if wet else 1.+.115*(1.-dot)**4))<1.e-6
                        for a,b in zip(base,c[:3])),'dark highlight or clipped fur')
            require((base,r)==evaluate((*c[:3],0.),dot),'alpha leak')
            cases += 1
    print('PASS',len(colors),'vertices,',count,'wet,',len(colors)-count,
          'matte,',cases,'angular byte controls. No native compilation.')


if __name__=='__main__':
    test()
