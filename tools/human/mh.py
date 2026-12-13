"""Reading MakeHuman's CC0 data: the hm08 base mesh, its targets (shape changes), the macro mix (gender, age,
muscle, weight, proportions, height), the rigs with their weights, and proxies (eyes, brows, lashes, teeth) fitted
to the body. Everything here works in MakeHuman's own space (decimetres, y up, the body facing +z, its left at +x),
which is glTF's space once scaled to metres.

The data comes from MakeHuman's asset server (released as CC0 in 2020): the base mesh, targets and rigs inside the
MPFB 2 package (files2.makehumancommunity.org/releases/mpfb-2.0.6-rc2.zip, folder mpfb/data), the system assets
(asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip). See library/bodies/real_human/CREDITS.md.
"""
import gzip, json, os
import numpy as np


def load_obj(path):
    """Points, uv points, and faces as (point indices, uv indices, group) of the OBJ at `path`."""
    vs, vts, faces = [], [], []
    group = ''
    with open(path, encoding='utf-8', errors='replace') as f:
        for line in f:
            if line.startswith('v '):
                p = line.split()
                vs.append((float(p[1]), float(p[2]), float(p[3])))
            elif line.startswith('vt '):
                p = line.split()
                vts.append((float(p[1]), float(p[2])))
            elif line.startswith('g '):
                group = line[2:].strip()
            elif line.startswith('f '):
                vi, ti = [], []
                for c in line.split()[1:]:
                    q = c.split('/')
                    vi.append(int(q[0]) - 1)
                    ti.append(int(q[1]) - 1 if len(q) > 1 and q[1] else -1)
                faces.append((vi, ti, group))
    return np.array(vs, dtype=np.float64), np.array(vts, dtype=np.float64), faces


def load_target(path):
    """A target: the points it moves and how far (MakeHuman's space)."""
    op = gzip.open if path.endswith('.gz') else open
    idx, d = [], []
    with op(path, 'rt') as f:
        for line in f:
            s = line.strip()
            if not s or s[0] in '#"':
                continue
            p = s.split()
            idx.append(int(p[0]))
            d.append((float(p[1]), float(p[2]), float(p[3])))
    return np.array(idx, dtype=np.int64), np.array(d, dtype=np.float64).reshape(-1, 3)


def _components(macro, name, value):
    out = []
    for part in macro['macrotargets'][name]['parts']:
        lo, hi = part['lowest'], part['highest']
        if lo < value < hi:
            t = (value - lo) / (hi - lo)
            if part['low']:
                out.append((part['low'], round(1 - t, 4)))
            if part['high']:
                out.append((part['high'], round(t, 4)))
    return out


def macro_stack(data, info, cutoff=0.01):
    """The targets and their amounts for a macro mix, as MakeHuman (MPFB's TargetService) works them out.
    `info`: gender, age, muscle, weight, proportions, height (0..1) and race {african, asian, caucasian}."""
    macro = json.load(open(os.path.join(data, 'targets/macrodetails/macro.json')))
    c = {k: _components(macro, k, info[k]) for k in ('gender', 'age', 'muscle', 'weight', 'proportions', 'height')}
    out = []
    for race, rw in info['race'].items():
        if rw <= 1e-4:
            continue
        for a in c['age']:
            for g in c['gender']:
                w = rw * g[1] * a[1]
                if w > cutoff:
                    out.append((f'macrodetails/{race}-{g[0]}-{a[0]}', w))
    for g in c['gender']:
        for a in c['age']:
            for m in c['muscle']:
                for wt in c['weight']:
                    w = g[1] * a[1] * m[1] * wt[1]
                    if w > cutoff:
                        out.append((f'macrodetails/universal-{g[0]}-{a[0]}-{m[0]}-{wt[0]}', w))
                    for h in c['height']:
                        wh = w * h[1]
                        if wh > cutoff:
                            out.append((f'macrodetails/height/{g[0]}-{a[0]}-{m[0]}-{wt[0]}-{h[0]}', wh))
                    for p in c['proportions']:
                        wp = w * p[1]
                        if wp > cutoff:
                            out.append((f'macrodetails/proportions/{g[0]}-{a[0]}-{m[0]}-{wt[0]}-{p[0]}', wp))
    return out


def apply_targets(points, data, stack):
    """`points` moved by every (target, amount) of `stack`; a target missing from the data is skipped (MakeHuman
    leaves out the ones that move nothing)."""
    out = points.copy()
    used = []
    for name, w in stack:
        path = os.path.join(data, 'targets', name + '.target.gz')
        if not os.path.exists(path):
            path = os.path.join(data, 'targets', name + '.target')
            if not os.path.exists(path):
                continue
        idx, d = load_target(path)
        out[idx] += d * w
        used.append((name, w))
    return out, used


def vertex_groups(data):
    """{group: point indices} of the base mesh (body, helper-*, joint-*)."""
    g = json.load(open(os.path.join(data, 'mesh_metadata/basemesh_vertex_groups.json')))
    out = {}
    for k, ranges in g.items():
        ids = []
        for r in ranges:
            ids.extend(range(r[0], r[1] + 1))
        out[k] = np.array(ids, dtype=np.int64)
    return out


def joint_place(points, groups, spec):
    """Where a bone's head or tail sits: the middle of its joint cube (or of the points it names)."""
    if spec['strategy'] == 'CUBE':
        return points[groups[spec['cube_name']]].mean(axis=0)
    if spec['strategy'] in ('MEAN', 'VERTEX'):
        ids = spec.get('vertex_indices') or [spec['vertex_index']]
        return points[np.array(ids)].mean(axis=0)
    raise ValueError('unknown joint strategy ' + spec['strategy'])


# Blender's z-up space and MakeHuman's (glTF's) y-up space: blender (x, y, z) is (x, z, -y) here.
TO_Y_UP = np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]], dtype=np.float64)


def _axis_angle(axis, angle):
    x, y, z = axis
    c, s = np.cos(angle), np.sin(angle)
    t = 1 - c
    return np.array([[t * x * x + c, t * x * y - s * z, t * x * z + s * y],
                     [t * x * y + s * z, t * y * y + c, t * y * z - s * x],
                     [t * x * z - s * y, t * y * z + s * x, t * z * z + c]])


def blender_bone_frame(head, tail, roll):
    """A bone's rest frame (columns: its x, y along the bone, z) from its head, tail and roll, made exactly as
    Blender makes it (vec_roll_to_mat3_normalized), in Blender's space."""
    nor = tail - head
    nor = nor / np.linalg.norm(nor)
    x, y, z = nor
    theta = 1.0 + y
    theta_alt = x * x + z * z
    B = np.eye(3)
    if theta > 6.1e-3 or theta_alt > (2.5e-4) ** 2:
        if theta <= 6.1e-3:
            theta = theta_alt * 0.5 + theta_alt * theta_alt * 0.125
        # Blender stores matrices by column: bMatrix[col][row]
        B[:, 0] = (1 - x * x / theta, -x, -x * z / theta)
        B[:, 1] = (x, y, z)
        B[:, 2] = (-x * z / theta, -z, 1 - z * z / theta)
    else:
        B = np.diag([-1.0, -1.0, 1.0])
    return _axis_angle(nor, roll) @ B


def build_rig(points, groups, rig):
    """The bones of a MakeHuman rig fitted to `points` (MakeHuman's space, any scale): a list of dicts with
    name, parent, head, tail and frame (3x3, columns = the bone's axes, y along it), parents before children."""
    bones = {}
    for name, b in rig.items():
        head = joint_place(points, groups, b['head'])
        tail = joint_place(points, groups, b['tail'])
        hb, tb = TO_Y_UP.T @ head, TO_Y_UP.T @ tail
        frame = TO_Y_UP @ blender_bone_frame(hb, tb, b.get('roll', 0.0))
        bones[name] = dict(name=name, parent=b.get('parent') or '', head=head, tail=tail, frame=frame)
    order, seen = [], set()

    def visit(n):
        if n in seen:
            return
        p = bones[n]['parent']
        if p:
            visit(p)
        seen.add(n)
        order.append(bones[n])
    for n in bones:
        visit(n)
    return order


def load_weights(path):
    """{bone: (point indices, amounts)} of a MakeHuman weights file."""
    w = json.load(open(path))['weights']
    out = {}
    for b, pairs in w.items():
        if pairs:
            a = np.array(pairs, dtype=np.float64)
            out[b] = (a[:, 0].astype(np.int64), a[:, 1])
    return out


def load_mhclo(path):
    """A proxy (eyes, brows, lashes, teeth...): its OBJ, and how each of its points hangs from three base points."""
    info = dict(refs=[], weights=[], offsets=[], scale={}, material=None, obj=None, delete=[])
    mode = None
    with open(path, encoding='utf-8', errors='replace') as f:
        for line in f:
            s = line.strip()
            if not s or s.startswith('#'):
                continue
            p = s.split()
            if p[0] in ('x_scale', 'y_scale', 'z_scale'):
                info['scale'][p[0][0]] = (int(p[1]), int(p[2]), float(p[3]))
            elif p[0] == 'obj_file':
                info['obj'] = os.path.join(os.path.dirname(path), p[1])
            elif p[0] == 'material':
                info['material'] = os.path.join(os.path.dirname(path), p[1])
            elif p[0] == 'verts':
                mode = 'verts'
            elif p[0] == 'delete_verts':
                mode = 'delete'
            elif p[0] in ('weights', 'offsets'):
                mode = None
            elif mode == 'verts' and len(p) >= 9 and p[0].lstrip('-').isdigit():
                info['refs'].append((int(p[0]), int(p[1]), int(p[2])))
                info['weights'].append((float(p[3]), float(p[4]), float(p[5])))
                info['offsets'].append((float(p[6]), float(p[7]), float(p[8])))
            elif mode == 'verts' and len(p) == 1 and p[0].isdigit():
                info['refs'].append((int(p[0]), int(p[0]), int(p[0])))
                info['weights'].append((1.0, 0.0, 0.0))
                info['offsets'].append((0.0, 0.0, 0.0))
            elif mode == 'delete':
                info['delete'].extend(int(t) for t in p if t.isdigit())
            else:
                mode = mode if p[0].lstrip('-').replace('.', '').isdigit() else None
    for k in ('refs', 'weights', 'offsets'):
        info[k] = np.array(info[k], dtype=np.float64 if k != 'refs' else np.int64)
    return info


def fit_proxy(info, points):
    """The proxy's points on this body (MakeHuman's proxy fitting: three weighted base points plus an offset scaled
    by how the body measures against the proxy's reference sizes)."""
    r, w, o = info['refs'], info['weights'], info['offsets']
    p = points[r[:, 0]] * w[:, :1] + points[r[:, 1]] * w[:, 1:2] + points[r[:, 2]] * w[:, 2:3]
    s = np.ones(3)
    for i, a in enumerate('xyz'):
        if a in info['scale']:
            v1, v2, ref = info['scale'][a]
            s[i] = abs(points[v1][i] - points[v2][i]) / ref
    return p + o * s
