"""Bake the PAL wrench light surfaces into a material usable by a loose prop."""
import collections
import copy
import json
import struct
import zlib

import parts


def orange_ramp(path):
    # A sampled ramp keeps the recessed rim darker than the center even on
    # prop renderers that use only the base-color texture.
    pixels = bytearray()
    for i in range(32):
        t = i / 31
        pixels.extend((round(220 + 35*t), round(86 + 115*t), round(9 + 79*t)))
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    path.write_bytes(b'\x89PNG\r\n\x1a\n' +
                     chunk(b'IHDR', struct.pack('>IIBBBBB', 32, 1, 8, 2, 0, 0, 0)) +
                     chunk(b'IDAT', zlib.compress(b'\0' + pixels)) + chunk(b'IEND', b''))


def bake(path):
    mesh = parts.Glb.read(path)
    doc = mesh.doc
    buf = bytearray(mesh.bin[:doc['buffers'][0]['byteLength']])

    def add(values, fmt, component, kind, target):
        buf.extend(bytes(-len(buf) % 4))
        start = len(buf)
        for value in values:
            buf.extend(struct.pack('<' + fmt, *value))
        views = doc['bufferViews']
        views.append(dict(buffer=0, byteOffset=start, byteLength=len(buf)-start, target=target))
        doc['accessors'].append(dict(bufferView=len(views)-1, componentType=component,
                                     count=len(values), type=kind))
        return len(doc['accessors'])-1

    material = len(doc['materials'])
    for group in doc['meshes']:
        for primitive in list(group['primitives']):
            attrs = primitive['attributes']
            if '_LIGHT_SLOT' not in attrs:
                continue
            slots = mesh.accessor(attrs['_LIGHT_SLOT'])[0]
            indices = [v for v, in mesh.accessor(primitive['indices'])[0]]
            shell, lights = [], []
            for i in range(0, len(indices), 3):
                tri = indices[i:i+3]
                (lights if all(slots[k] == (-2.0,) for k in tri) else shell).extend(tri)
            if not lights:
                continue
            lit = copy.deepcopy(primitive)
            group['primitives'].append(lit)
            if shell:
                primitive['indices'] = add([(k,) for k in shell], 'I', 5125, 'SCALAR', 34963)
            else:
                group['primitives'].remove(primitive)
            lit['indices'] = add([(k,) for k in lights], 'I', 5125, 'SCALAR', 34963)
            lit['material'] = material
            # The round lenses have triangle fans. UVs survive vertex splits at
            # their seams; count each side independently by position and UV.
            pos = mesh.accessor(attrs['POSITION'])[0]
            uv = mesh.accessor(attrs['TEXCOORD_0'])[0]
            keys = list(zip(pos, uv))
            hits = collections.Counter(keys[k] for k in lights)
            centers = {key for key, count in hits.items() if count >= 5}
            rims = set()
            for i in range(0, len(lights), 3):
                face = {keys[k] for k in lights[i:i+3]}
                if face & centers:
                    rims.update(face - centers)
            coords = [(0.98 if key in centers else 0.02 if key in rims else 0.52, 0.5)
                      for key in keys]
            del lit['attributes']['_LIGHT_SLOT']
            lit['attributes']['TEXCOORD_0'] = add(coords, 'ff', 5126, 'VEC2', 34962)
    if not any(p.get('material') == material for m in doc['meshes'] for p in m['primitives']):
        return
    orange_ramp(path.parent/'wrench-orange.png')
    doc['images'].append(dict(uri='wrench-orange.png'))
    doc['textures'].append(dict(source=len(doc['images'])-1))
    tex = dict(index=len(doc['textures'])-1)
    doc['materials'].append(dict(name='wrench_orange', doubleSided=True,
                                 pbrMetallicRoughness=dict(baseColorTexture=tex, metallicFactor=0, roughnessFactor=1),
                                 emissiveTexture=tex, emissiveFactor=[0.6,0.6,0.6]))
    doc['buffers'][0]['byteLength'] = len(buf)
    buf.extend(bytes(-len(buf) % 4))
    js = json.dumps(doc, separators=(',', ':')).encode()
    js += b' ' * (-len(js) % 4)
    path.write_bytes(struct.pack('<4sIIII', b'glTF', 2, 28+len(js)+len(buf), len(js), 0x4e4f534a) +
                     js + struct.pack('<II', len(buf), 0x004e4942) + buf)
