"""Builds the real human (library/bodies/real_human/real_human.glb) from MakeHuman's CC0 data and a recipe:
the hm08 base body shaped by MakeHuman's measured targets, smoothed once (Catmull-Clark), its game-engine rig
(53 bones) and painted weights, the high-poly eyes, strand brows and lashes, teeth and tongue fitted to it, the
photo skin's pictures, and the moves (tools/human/retarget.py).

  python3 tools/human/build_human.py --recipe library/bodies/real_human/recipe.json --data <unpacked packs> \
      --out library/bodies/real_human/real_human.glb

<unpacked packs>: a folder holding mpfb/ (mpfb-2.0.6-rc2.zip), sys/ (makehuman_system_assets_cc0.zip), skins02/,
brows/ (eyebrows01_cc0.zip), lashes/ (eyelashes01_cc0.zip) and the animation packs (see CREDITS.md for where each
comes from)."""
import argparse, io, json, os, sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mh  # noqa: E402
from gltf_write import Glb  # noqa: E402
from subdiv import catmull_clark  # noqa: E402

SCALE = 0.1  # MakeHuman's decimetres to metres


def vertex_normals(pts, faces):
    n = np.zeros_like(pts)
    for k in range(1, faces.shape[1] - 1):
        fn = np.cross(pts[faces[:, k]] - pts[faces[:, 0]], pts[faces[:, k + 1]] - pts[faces[:, 0]])
        for c in (0, k, k + 1):
            np.add.at(n, faces[:, c], fn)
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)


def split_by_uv(pts, faces, face_uv, uvs, per_point):
    """glTF wants one uv a point: a point used with two uvs (on a seam) becomes two. Returns the new points'
    source index, their uvs and the faces renumbered."""
    pair = np.stack([faces.reshape(-1), face_uv.reshape(-1)], axis=1)
    uniq, inv = np.unique(pair, axis=0, return_inverse=True)
    return uniq[:, 0], uvs[uniq[:, 1]], inv.reshape(faces.shape)


def triangles(faces):
    if faces.shape[1] == 3:
        return faces
    # split each quad along its shorter diagonal later; here simply 0-1-2, 0-2-3
    return np.concatenate([faces[:, [0, 1, 2]], faces[:, [0, 2, 3]]])


def tangents(pos, nrm, uv, tris):
    t = np.zeros_like(pos)
    b = np.zeros_like(pos)
    p0, p1, p2 = pos[tris[:, 0]], pos[tris[:, 1]], pos[tris[:, 2]]
    w0, w1, w2 = uv[tris[:, 0]], uv[tris[:, 1]], uv[tris[:, 2]]
    e1, e2 = p1 - p0, p2 - p0
    d1, d2 = w1 - w0, w2 - w0
    r = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
    r = np.where(np.abs(r) < 1e-12, 1e-12, r)
    sd = (e1 * d2[:, 1:2] - e2 * d1[:, 1:2]) / r[:, None]
    td = (e2 * d1[:, 0:1] - e1 * d2[:, 0:1]) / r[:, None]
    for k in range(3):
        np.add.at(t, tris[:, k], sd)
        np.add.at(b, tris[:, k], td)
    t = t - nrm * (t * nrm).sum(1, keepdims=True)
    t /= np.maximum(np.linalg.norm(t, axis=1, keepdims=True), 1e-12)
    w = np.where((np.cross(nrm, t) * b).sum(1) < 0, -1.0, 1.0)
    return np.concatenate([t, w[:, None]], axis=1)


def top4(W):
    """The four strongest pulls of each point, summing to one."""
    idx = np.argsort(-W, axis=1)[:, :4]
    w = np.take_along_axis(W, idx, axis=1)
    s = w.sum(1, keepdims=True)
    w = np.where(s > 0, w / np.maximum(s, 1e-12), np.array([1, 0, 0, 0]))
    # stored as whole numbers out of 65535 (glTF's normalised shorts), still summing to one
    q = np.round(w * 65535).astype(np.int64)
    q[:, 0] += 65535 - q.sum(1)
    return idx.astype(np.uint8), q.astype(np.uint16)



def jpg_bytes(img, q=90):
    b = io.BytesIO()
    img.convert('RGB').save(b, format='JPEG', quality=q, subsampling=0)
    return b.getvalue()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--recipe', required=True)
    ap.add_argument('--data', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--no-moves', action='store_true')
    a = ap.parse_args()
    R = json.load(open(a.recipe))
    D = a.data
    MP = os.path.join(D, 'mpfb/mpfb/data')
    base_pts, base_uvs, faces = mh.load_obj(os.path.join(MP, '3dobjs/base.obj'))
    groups = mh.vertex_groups(MP)
    stack = mh.macro_stack(MP, R['shape'])
    stack += [(k, v) for k, v in R.get('targets', {}).items()]
    pts, used = mh.apply_targets(base_pts, MP, stack)
    body_ids = groups['body']
    lift = -pts[body_ids, 1].min()

    def to_m(p):
        q = p * SCALE
        q[:, 1] += lift * SCALE
        return q

    # the body: its quads, smoothed once
    bf = [f for f in faces if f[2] == 'body']
    quads = np.array([f[0] for f in bf], np.int64)
    quad_uv = np.array([f[1] for f in bf], np.int64)
    rig = json.load(open(os.path.join(MP, f"rigs/standard/rig.{R['rig']}.json")))
    bones = mh.build_rig(pts, groups, rig)
    names = [b['name'] for b in bones]
    bi = {n: i for i, n in enumerate(names)}
    wts = mh.load_weights(os.path.join(MP, f"rigs/standard/weights.{R['rig']}.json"))
    W = np.zeros((len(pts), len(names)))
    for b, (ids, w) in wts.items():
        if b in bi:
            W[ids, bi[b]] += w
    s = W.sum(1, keepdims=True)
    W = np.where(s > 0, W / np.maximum(s, 1e-12), 0)
    missing = [i for i in body_ids if s[i, 0] <= 0]
    if missing:
        print(f'{len(missing)} body points without pulls')
    bpts = pts.copy()
    levels = int(R.get('smooth', 1))
    used_ids = np.unique(quads)
    remap = -np.ones(len(pts), np.int64)
    remap[used_ids] = np.arange(len(used_ids))
    cpts, cq, cW = pts[used_ids], remap[quads], W[used_ids]
    cuv, cquv = base_uvs, quad_uv
    for _ in range(levels):
        cpts, cq, cquv, cuv, (cW,) = catmull_clark(cpts, cq, cquv, cuv, (cW,))
    cpts_m = to_m(cpts)
    nrm = vertex_normals(cpts_m, cq)
    src, suv, sf = split_by_uv(cpts_m, cq, cquv, cuv, None)
    body = dict(name='body', pos=cpts_m[src], nrm=nrm[src], uv=suv, tris=triangles(sf), W=cW[src], mat='skin')
    print('body', len(body['pos']), 'points', len(body['tris']), 'triangles')

    # the fitted parts
    parts = [body]
    for p in R['parts']:
        info = mh.load_mhclo(os.path.join(D, p['mhclo']))
        ppts = mh.fit_proxy(info, pts)
        opts, ouvs, ofaces = mh.load_obj(info['obj'])
        if len(ppts) != len(opts):
            print(p['mhclo'], 'fits', len(ppts), 'points of', len(opts))
        pf = np.array([f[0] for f in ofaces if len(f[0]) in (3, 4)], dtype=object)
        # mixed tris and quads: make triangles directly
        tri, tuv = [], []
        for vi, ti, g in ofaces:
            for k in range(1, len(vi) - 1):
                tri.append((vi[0], vi[k], vi[k + 1]))
                tuv.append((ti[0], ti[k], ti[k + 1]))
        tri, tuv = np.array(tri, np.int64), np.array(tuv, np.int64)
        pm = to_m(ppts)
        pn = vertex_normals(pm, tri)
        pW = (W[info['refs'][:, 0]] * info['weights'][:, :1] + W[info['refs'][:, 1]] * info['weights'][:, 1:2] +
              W[info['refs'][:, 2]] * info['weights'][:, 2:3])
        lost = pW.sum(1) <= 1e-6
        if lost.any():
            pW[lost, bi[p.get('bone', 'head')]] = 1
        pW /= pW.sum(1, keepdims=True)
        if len(ouvs) and (tuv >= 0).all():
            src, suv, sf = split_by_uv(pm, tri, tuv, ouvs, None)
        else:
            src, suv, sf = np.arange(len(pm)), np.zeros((len(pm), 2)), tri
        parts.append(dict(name=p['name'], pos=pm[src], nrm=pn[src], uv=suv, tris=sf, W=pW[src], mat=p['material']))
        print(p['name'], len(src), 'points', len(sf), 'triangles')

    g = Glb()
    # pictures and materials
    mats = {}
    for name, m in R['materials'].items():
        gm = dict(name=name, pbrMetallicRoughness=dict(baseColorFactor=m.get('color', [1, 1, 1, 1]),
                                                       metallicFactor=0.0, roughnessFactor=m.get('roughness', 0.5)))
        if 'color_picture' in m:
            im = Image.open(os.path.join(D, m['color_picture']))
            im = im.convert('RGB') if im.mode != 'RGB' else im
            gm['pbrMetallicRoughness']['baseColorTexture'] = dict(index=g.image(jpg_bytes(im, 92), 'image/jpeg'))
        if 'normal_picture' in m:
            im = Image.open(os.path.join(D, m['normal_picture'])).convert('RGB')
            gm['normalTexture'] = dict(index=g.image(jpg_bytes(im, 92), 'image/jpeg'), scale=m.get('normal_scale', 1.0))
        if 'shine_picture' in m:
            # MakeHuman's specular picture (bright = shinier) as glTF's roughness (green)
            sp = np.asarray(Image.open(os.path.join(D, m['shine_picture'])).convert('L'), np.float32) / 255.0
            lo, hi = m.get('roughness_range', [0.3, 0.65])
            rough = hi + (lo - hi) * np.clip((sp - sp.mean()) * 2.5 + 0.5, 0, 1)
            mr = np.zeros(sp.shape + (3,), np.uint8)
            mr[..., 1] = np.clip(rough * 255, 0, 255).astype(np.uint8)
            gm['pbrMetallicRoughness']['metallicRoughnessTexture'] = dict(index=g.image(jpg_bytes(Image.fromarray(mr), 92), 'image/jpeg'))
            gm['pbrMetallicRoughness']['roughnessFactor'] = 1.0
        if 'specular' in m:  # the mirror's strength (glTF's own 4% times this; skin about 0.7)
            gm.setdefault('extensions', {})['KHR_materials_specular'] = dict(specularFactor=m['specular'])
            g.j.setdefault('extensionsUsed', [])
            if 'KHR_materials_specular' not in g.j['extensionsUsed']:
                g.j['extensionsUsed'].append('KHR_materials_specular')
        if m.get('double_sided'):
            gm['doubleSided'] = True
        if m.get('extras'):
            gm['extras'] = m['extras']
        mats[name] = g.material(gm)

    # the skeleton: a node a bone, each placed from its parent
    world = []
    for b in bones:
        M = np.eye(4)
        M[:3, :3] = b['frame']
        M[:3, 3] = to_m(b['head'][None])[0]
        world.append(M)
    from retarget import quat_from_matrix  # noqa: E402
    joint_nodes = []
    for i, b in enumerate(bones):
        pi = bi[b['parent']] if b['parent'] else -1
        L = np.linalg.inv(world[pi]) @ world[i] if pi >= 0 else world[i]
        q = quat_from_matrix(L[:3, :3])
        n = dict(name=b['name'], translation=[float(x) for x in L[:3, 3]], rotation=[float(x) for x in q])
        joint_nodes.append(g.node(n, root=(pi < 0)))
    for i, b in enumerate(bones):
        kids = [joint_nodes[k] for k, c in enumerate(bones) if c['parent'] == b['name']]
        if kids:
            g.j['nodes'][joint_nodes[i]]['children'] = kids
    ibm = np.stack([np.linalg.inv(M).T for M in world]).astype(np.float32)  # column-major
    g.j['skins'].append(dict(name=R['name'], joints=joint_nodes, inverseBindMatrices=g.accessor(ibm, 'MAT4'),
                             skeleton=joint_nodes[0]))
    for p in parts:
        tri = p['tris'].astype(np.uint32)
        tan = tangents(p['pos'], p['nrm'], p['uv'], tri)
        J, Wt = top4(p['W'])
        attrs = dict(POSITION=g.accessor(p['pos'].astype(np.float32), 'VEC3', 34962, minmax=True),
                     NORMAL=g.accessor(p['nrm'].astype(np.float32), 'VEC3', 34962),
                     TANGENT=g.accessor(tan.astype(np.float32), 'VEC4', 34962),
                     TEXCOORD_0=g.accessor(np.stack([p['uv'][:, 0], 1 - p['uv'][:, 1]], 1).astype(np.float32), 'VEC2', 34962),
                     JOINTS_0=g.accessor(J, 'VEC4', 34962), WEIGHTS_0=g.accessor(Wt, 'VEC4', 34962, normalized=True))
        prim = dict(attributes=attrs, indices=g.accessor(tri.reshape(-1), 'SCALAR', 34963), material=mats[p['mat']])
        mi = g.mesh(p['name'], [prim])
        g.node(dict(name=p['name'], mesh=mi, skin=0), root=True)

    if not a.no_moves:
        import retarget  # noqa: E402
        retarget.add_moves(g, R, D, bones, world, joint_nodes)
    n = g.save(a.out)
    print('wrote', a.out, round(n / 1e6, 2), 'MB')


if __name__ == '__main__':
    main()
