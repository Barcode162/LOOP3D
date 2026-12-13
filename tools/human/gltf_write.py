"""A small glTF 2.0 binary (.glb) writer: meshes with their attributes, materials and pictures, a node tree, one
skin, and animations. Just what the human needs; read back by the engine's own reader (engine/geometry/gltf.cpp)."""
import json, struct
import numpy as np


class Glb:
    def __init__(self):
        self.bin = bytearray()
        self.j = dict(asset=dict(version='2.0', generator='Loop3D tools/human'), scene=0, scenes=[dict(nodes=[])],
                      nodes=[], meshes=[], materials=[], textures=[], images=[], samplers=[], accessors=[],
                      bufferViews=[], buffers=[], skins=[], animations=[])

    def _view(self, data, target=None):
        while len(self.bin) % 4:
            self.bin.append(0)
        off = len(self.bin)
        self.bin.extend(data)
        v = dict(buffer=0, byteOffset=off, byteLength=len(data))
        if target:
            v['target'] = target
        self.j['bufferViews'].append(v)
        return len(self.j['bufferViews']) - 1

    def accessor(self, arr, kind, target=None, minmax=False, normalized=False):
        """`kind`: SCALAR, VEC2, VEC3, VEC4 or MAT4. The array's dtype picks the component type."""
        arr = np.ascontiguousarray(arr)
        ctype = {np.dtype('float32'): 5126, np.dtype('uint16'): 5123, np.dtype('uint32'): 5125,
                 np.dtype('uint8'): 5121}[arr.dtype]
        n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[kind]
        a = dict(bufferView=self._view(arr.tobytes(), target), componentType=ctype, count=int(arr.size // n), type=kind)
        if normalized:
            a['normalized'] = True
        if minmax:
            flat = arr.reshape(-1, n)
            a['min'] = [float(x) for x in flat.min(axis=0)]
            a['max'] = [float(x) for x in flat.max(axis=0)]
        self.j['accessors'].append(a)
        return len(self.j['accessors']) - 1

    def image(self, data, mime):
        self.j['images'].append(dict(bufferView=self._view(data), mimeType=mime))
        if not self.j['samplers']:
            self.j['samplers'].append(dict(magFilter=9729, minFilter=9987, wrapS=10497, wrapT=10497))
        self.j['textures'].append(dict(source=len(self.j['images']) - 1, sampler=0))
        return len(self.j['textures']) - 1

    def material(self, m):
        self.j['materials'].append(m)
        return len(self.j['materials']) - 1

    def mesh(self, name, prims):
        self.j['meshes'].append(dict(name=name, primitives=prims))
        return len(self.j['meshes']) - 1

    def node(self, n, root=False):
        self.j['nodes'].append(n)
        i = len(self.j['nodes']) - 1
        if root:
            self.j['scenes'][0]['nodes'].append(i)
        return i

    def save(self, path):
        j = {k: v for k, v in self.j.items() if v != []}
        j['buffers'] = [dict(byteLength=len(self.bin))]
        js = json.dumps(j, separators=(',', ':')).encode()
        while len(js) % 4:
            js += b' '
        while len(self.bin) % 4:
            self.bin.append(0)
        total = 12 + 8 + len(js) + 8 + len(self.bin)
        with open(path, 'wb') as f:
            f.write(struct.pack('<III', 0x46546C67, 2, total))
            f.write(struct.pack('<II', len(js), 0x4E4F534A))
            f.write(js)
            f.write(struct.pack('<II', len(self.bin), 0x004E4942))
            f.write(self.bin)
        return total
