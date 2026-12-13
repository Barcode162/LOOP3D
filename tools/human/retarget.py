"""Moves for the real human: clips from other skeletons (Quaternius' Universal Animation Library, CC0) carried
onto the MakeHuman rig. The rule: both skeletons are put in one shared pose (the source's T-pose, the target's
bones turned to point the same ways), and from then on each target bone turns in the world exactly as its source
bone turns away from that shared pose. The hips' travel is scaled by how much longer the target's legs are.
The clips are written into the .glb as glTF animations, sampled at 30 frames a second."""
import json, os, struct
import numpy as np


# ---------------------------------------------------------------- quaternions (x, y, z, w), as glTF
def quat_from_matrix(m):
    m = np.asarray(m, np.float64)
    t = m[0, 0] + m[1, 1] + m[2, 2]
    if t > 0:
        s = np.sqrt(t + 1.0) * 2
        q = [(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, 0.25 * s]
    elif m[0, 0] > m[1, 1] and m[0, 0] > m[2, 2]:
        s = np.sqrt(1.0 + m[0, 0] - m[1, 1] - m[2, 2]) * 2
        q = [0.25 * s, (m[0, 1] + m[1, 0]) / s, (m[0, 2] + m[2, 0]) / s, (m[2, 1] - m[1, 2]) / s]
    elif m[1, 1] > m[2, 2]:
        s = np.sqrt(1.0 + m[1, 1] - m[0, 0] - m[2, 2]) * 2
        q = [(m[0, 1] + m[1, 0]) / s, 0.25 * s, (m[1, 2] + m[2, 1]) / s, (m[0, 2] - m[2, 0]) / s]
    else:
        s = np.sqrt(1.0 + m[2, 2] - m[0, 0] - m[1, 1]) * 2
        q = [(m[0, 2] + m[2, 0]) / s, (m[1, 2] + m[2, 1]) / s, 0.25 * s, (m[1, 0] - m[0, 1]) / s]
    q = np.array(q)
    return q / np.linalg.norm(q)


def matrix_from_quat(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def rot_between(a, b):
    """The smallest turn taking direction a to direction b."""
    a = a / np.linalg.norm(a)
    b = b / np.linalg.norm(b)
    v = np.cross(a, b)
    c = float(np.dot(a, b))
    if c < -0.999999:
        axis = np.cross(a, [1, 0, 0])
        if np.linalg.norm(axis) < 1e-6:
            axis = np.cross(a, [0, 1, 0])
        axis /= np.linalg.norm(axis)
        K = np.array([[0, -axis[2], axis[1]], [axis[2], 0, -axis[0]], [-axis[1], axis[0], 0]])
        return np.eye(3) + 2 * K @ K
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + K + K @ K * (1 / (1 + c))


# ---------------------------------------------------------------- reading a source .glb
def load_glb(path):
    b = open(path, 'rb').read()
    off = 12
    js = binc = None
    while off < len(b):
        cl, ct = struct.unpack_from('<II', b, off)
        off += 8
        if ct == 0x4E4F534A:
            js = json.loads(b[off:off + cl])
        elif ct == 0x004E4942:
            binc = b[off:off + cl]
        off += cl
    return js, binc


def read_accessor(js, binc, i):
    a = js['accessors'][i]
    v = js['bufferViews'][a['bufferView']]
    n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
    dt = {5126: np.float32, 5123: np.uint16, 5125: np.uint32, 5121: np.uint8, 5122: np.int16, 5120: np.int8}[a['componentType']]
    stride = v.get('byteStride', 0)
    start = v.get('byteOffset', 0) + a.get('byteOffset', 0)
    item = np.dtype(dt).itemsize * n
    if stride and stride != item:
        raw = np.frombuffer(binc, np.uint8, count=stride * (a['count'] - 1) + item, offset=start)
        out = np.stack([np.frombuffer(raw[k * stride:k * stride + item].tobytes(), dt) for k in range(a['count'])])
    else:
        out = np.frombuffer(binc, dt, count=a['count'] * n, offset=start).reshape(a['count'], n)
    out = out.astype(np.float64)
    if a.get('normalized'):
        out /= {np.uint8: 255.0, np.uint16: 65535.0, np.int8: 127.0, np.int16: 32767.0}[dt]
    return out


class Source:
    """A skeleton and its clips from a .glb: every node's rest place, its parent, and per clip the sampled
    rotations and positions of the nodes it moves."""

    def __init__(self, path):
        self.js, self.bin = load_glb(path)
        nodes = self.js['nodes']
        self.names = [n.get('name', f'n{i}') for i, n in enumerate(nodes)]
        self.parent = [-1] * len(nodes)
        for i, n in enumerate(nodes):
            for c in n.get('children', []):
                self.parent[c] = i
        self.rest_t = np.array([n.get('translation', [0, 0, 0]) for n in nodes], np.float64)
        self.rest_r = np.array([n.get('rotation', [0, 0, 0, 1]) for n in nodes], np.float64)
        self.rest_s = np.array([n.get('scale', [1, 1, 1]) for n in nodes], np.float64)
        self.order = []
        seen = set()

        def visit(i):
            if i in seen:
                return
            if self.parent[i] >= 0:
                visit(self.parent[i])
            seen.add(i)
            self.order.append(i)
        for i in range(len(nodes)):
            visit(i)
        self.clips = {a.get('name', f'clip{k}'): a for k, a in enumerate(self.js.get('animations', []))}

    def length(self, clip):
        a = self.clips[clip]
        return max(read_accessor(self.js, self.bin, s['input']).max() for s in a['samplers'])

    def sample(self, clip, times):
        """Local (t, r, s) of every node at each of `times` (F, N, 3/4/3)."""
        F, N = len(times), len(self.names)
        t = np.repeat(self.rest_t[None], F, 0)
        r = np.repeat(self.rest_r[None], F, 0)
        s = np.repeat(self.rest_s[None], F, 0)
        a = self.clips[clip]
        for ch in a['channels']:
            node = ch['target'].get('node')
            path = ch['target']['path']
            if node is None or path not in ('translation', 'rotation', 'scale'):
                continue
            smp = a['samplers'][ch['sampler']]
            kt = read_accessor(self.js, self.bin, smp['input'])[:, 0]
            kv = read_accessor(self.js, self.bin, smp['output'])
            if smp.get('interpolation') == 'CUBICSPLINE':
                kv = kv.reshape(len(kt), 3, -1)[:, 1]
            out = np.empty((F, kv.shape[1]))
            for fi, tt in enumerate(times):
                j = np.searchsorted(kt, tt, side='right') - 1
                if j < 0:
                    out[fi] = kv[0]
                elif j >= len(kt) - 1 or smp.get('interpolation') == 'STEP':
                    out[fi] = kv[min(j, len(kt) - 1)]
                else:
                    u = (tt - kt[j]) / max(kt[j + 1] - kt[j], 1e-9)
                    if path == 'rotation':
                        out[fi] = slerp(kv[j], kv[j + 1], u)
                    else:
                        out[fi] = kv[j] * (1 - u) + kv[j + 1] * u
            {'translation': t, 'rotation': r, 'scale': s}[path][:, node] = out
        return t, r, s

    def world(self, t, r, s):
        """World rotation matrices (F, N, 3, 3) and positions (F, N, 3) from locals."""
        F, N = t.shape[0], t.shape[1]
        R = np.zeros((F, N, 3, 3))
        P = np.zeros((F, N, 3))
        S = np.zeros((F, N, 3))
        for f in range(F):
            for i in self.order:
                Ri = matrix_from_quat(r[f, i])
                p = self.parent[i]
                if p < 0:
                    R[f, i], P[f, i], S[f, i] = Ri, t[f, i], s[f, i]
                else:
                    R[f, i] = R[f, p] @ Ri
                    P[f, i] = P[f, p] + R[f, p] @ (S[f, p] * t[f, i])
                    S[f, i] = S[f, p] * s[f, i]
        return R, P


def slerp(a, b, u):
    a = np.asarray(a, np.float64)
    b = np.asarray(b, np.float64)
    d = float(np.dot(a, b))
    if d < 0:
        b, d = -b, -d
    if d > 0.9995:
        q = a + (b - a) * u
        return q / np.linalg.norm(q)
    th = np.arccos(d)
    return (np.sin((1 - u) * th) * a + np.sin(u * th) * b) / np.sin(th)


# ---------------------------------------------------------------- the carry-over
_RIGIFY = [('hips', 'pelvis'), ('spine.001', 'spine_01'), ('spine.002', 'spine_02'), ('spine.003', 'spine_03'),
           ('neck', 'neck_01'), ('head', 'head'), ('shoulder', 'clavicle'), ('upper_arm', 'upperarm'),
           ('forearm', 'lowerarm'), ('hand', 'hand'), ('thigh', 'thigh'), ('shin', 'calf'), ('foot', 'foot'),
           ('toe', 'ball'), ('f_index', 'index'), ('f_middle', 'middle'), ('f_ring', 'ring'), ('f_pinky', 'pinky'),
           ('thumb', 'thumb')]


# CMU's Acclaim skeleton (the root is at the hips)
_CMU = {'root': 'pelvis', 'lowerback': 'spine_01', 'upperback': 'spine_02', 'thorax': 'spine_03',
        'lowerneck': 'neck_01', 'head': 'head', 'lclavicle': 'clavicle_l', 'lhumerus': 'upperarm_l',
        'lradius': 'lowerarm_l', 'lwrist': 'hand_l', 'lfemur': 'thigh_l', 'ltibia': 'calf_l', 'lfoot': 'foot_l',
        'ltoes': 'ball_l', 'rclavicle': 'clavicle_r', 'rhumerus': 'upperarm_r', 'rradius': 'lowerarm_r',
        'rwrist': 'hand_r', 'rfemur': 'thigh_r', 'rtibia': 'calf_r', 'rfoot': 'foot_r', 'rtoes': 'ball_r'}


def canonical(name, cmu=False):
    """One name for the same bone across rigs: Unreal's (pelvis, spine_01, upperarm_l, index_01_l ...).
    Rigify's deforming bones (DEF-upper_arm.L, DEF-f_index.01.L ...) and CMU's Acclaim bones are renamed to it."""
    n = name
    if cmu:
        return _CMU.get(n, 'cmu_' + n)
    if n.startswith('DEF-'):
        n = n[4:]
        side = ''
        if n.endswith('.L') or n.endswith('.R'):
            side = '_' + n[-1].lower()
            n = n[:-2]
        num = ''
        for base, ue in _RIGIFY:
            if n == base:
                return ue + side
            if n.startswith(base + '.'):
                num = n[len(base) + 1:]
                return f'{ue}_{int(num):02d}{side}'
        return n.lower() + side
    return n.lower()


def is_cmu(names):
    return 'lhumerus' in names


def _name_map(src_names, tgt_names):
    lower = {}
    cmu = is_cmu(src_names)
    for i, n in enumerate(src_names):
        lower.setdefault(canonical(n, cmu), i)
    m = {}
    for ti, tn in enumerate(tgt_names):
        si = lower.get(canonical(tn))
        if si is not None:
            m[ti] = si
    return m


def _first_child_dir(world_pos, parent_of, i, names):
    kids = [k for k, p in enumerate(parent_of) if p == i and 'leaf' not in names[k].lower()]
    if not kids:
        kids = [k for k, p in enumerate(parent_of) if p == i]
    if not kids:
        return None
    # the child farthest along (the main line of a limb or the spine)
    tips = world_pos[kids]
    d = tips.mean(axis=0) - world_pos[i] if len(kids) > 1 else tips[0] - world_pos[i]
    if np.linalg.norm(d) < 1e-6:
        return None
    return d / np.linalg.norm(d)


def _basis(names, P):
    """The body's own axes in a pose: its left, its up, its front (columns), from hips, thighs and head."""
    cmu = is_cmu(names)
    c = {canonical(n, cmu): i for i, n in enumerate(names)}
    up = P[c['head']] - P[c['pelvis']]
    up /= np.linalg.norm(up)
    left = P[c['thigh_l']] - P[c['thigh_r']]
    left -= up * np.dot(left, up)
    left /= np.linalg.norm(left)
    return np.stack([left, up, np.cross(left, up)], axis=1)


def retarget_clip(src, clip, tgt_names, tgt_parent, tgt_world_rest, ref_clip, fps=30.0, span=None):
    """The clip carried onto the target: per frame each target bone's local rotation (F, B, 4) and the hips' and
    root's local positions."""
    m = _name_map(src.names, tgt_names)
    B = len(tgt_names)
    # the shared pose: the source's T-pose (its reference clip's first frame)
    if ref_clip in src.clips:
        rt, rr, rs = src.sample(ref_clip, [0.0])
    else:  # the skeleton's own rest pose is the shared pose
        rt, rr, rs = src.rest_t[None], src.rest_r[None], src.rest_s[None]
    SR, SP = src.world(rt, rr, rs)
    SR, SP = SR[0], SP[0]
    TR = np.array([w[:3, :3] for w in tgt_world_rest])
    TP = np.array([w[:3, 3] for w in tgt_world_rest])
    # the turn from the source's world to the target's, so both bodies face the same way
    Q = _basis(tgt_names, TP) @ _basis(src.names, SP).T
    # the target's bones turned, parents first, to point as the source's do
    TRref, TPref = TR.copy(), TP.copy()
    for i in range(B):  # bones are stored parents first
        p = tgt_parent[i]
        if p >= 0:
            dRp = TRref[p] @ TR[p].T
            TRref[i] = dRp @ TR[i]
            TPref[i] = TPref[p] + dRp @ (TP[i] - TP[p])
        if i in m and canonical(tgt_names[i]) not in ('root', 'pelvis'):
            ds = _first_child_dir(SP, src.parent, m[i], src.names)
            kids = [k for k in range(B) if tgt_parent[k] == i]
            if ds is not None and kids:
                carry = TRref[i] @ TR[i].T
                tips = np.array([TPref[i] + carry @ (TP[k] - TP[i]) for k in kids])
                dt = (tips.mean(axis=0) if len(kids) > 1 else tips[0]) - TPref[i]
                if np.linalg.norm(dt) > 1e-6:
                    TRref[i] = rot_between(dt, Q @ ds) @ TRref[i]
    # sample the clip
    t0 = span[0] if span else 0.0
    t1 = span[1] if span else src.length(clip)
    n = max(2, int(round((t1 - t0) * fps)) + 1)
    times = np.linspace(t0, t1, n)
    t, r, s = src.sample(clip, times)
    times = times - t0
    WR, WP = src.world(t, r, s)
    F = len(times)
    local_q = np.zeros((F, B, 4))
    hips_pos = np.zeros((F, 3))
    root_pos = np.zeros((F, 3))
    pelvis_t = tgt_names.index('pelvis')
    root_i = tgt_names.index('Root') if 'Root' in tgt_names else -1
    si_pelvis = m[pelvis_t]
    # legs: how much longer the target's are (hip height above the feet, along the body's up)
    up_s = _basis(src.names, SP)[:, 1]
    feet_s = [i for i, n in enumerate(src.names) if canonical(n, is_cmu(src.names)) in ('foot_l', 'foot_r', 'ball_l', 'ball_r')]
    feet_t = [i for i, n in enumerate(tgt_names) if canonical(n) in ('foot_l', 'foot_r', 'ball_l', 'ball_r')]
    src_hip_h = np.dot(SP[si_pelvis], up_s) - min(np.dot(SP[i], up_s) for i in feet_s)
    tgt_hip_h = TPref[pelvis_t][1] - min(TPref[i][1] for i in feet_t)
    k = tgt_hip_h / max(src_hip_h, 1e-6)
    D0 = Q @ WP[0, si_pelvis]
    floor_s = min((Q @ WP[f, i])[1] for f in range(F) for i in feet_s) - 0.025  # feet joints sit above the floor
    for f in range(F):
        Wt = np.zeros((B, 3, 3))
        for i in range(B):
            if i in m:
                si = m[i]
                Wt[i] = Q @ (WR[f, si] @ SR[si].T) @ Q.T @ TRref[i]
            else:
                p = tgt_parent[i]
                Wt[i] = (Wt[p] @ (TRref[p].T @ TRref[i])) if p >= 0 else TRref[i]
        for i in range(B):
            p = tgt_parent[i]
            L = Wt[p].T @ Wt[i] if p >= 0 else Wt[i]
            local_q[f, i] = quat_from_matrix(L)
        # hips: their height above the source's floor, scaled; their travel from where the clip starts, scaled
        D = Q @ WP[f, si_pelvis]
        hips_world = np.array([TPref[pelvis_t][0] + (D[0] - D0[0]) * k, (D[1] - floor_s) * k,
                               TPref[pelvis_t][2] + (D[2] - D0[2]) * k])
        if root_i >= 0 and root_i in m:
            root_world = TPref[root_i] + Q @ (WP[f, m[root_i]] - SP[m[root_i]]) * k
        else:
            root_world = TPref[root_i] if root_i >= 0 else np.zeros(3)
        root_pos[f] = root_world
        Rroot = Wt[root_i] if root_i >= 0 else np.eye(3)
        hips_pos[f] = Rroot.T @ (hips_world - root_world)
    for f in range(1, F):
        flip = (local_q[f] * local_q[f - 1]).sum(1) < 0
        local_q[f, flip] *= -1
    return times, local_q, hips_pos, root_pos


def add_moves(g, R, D, bones, world, joint_nodes):
    """Writes each clip the recipe asks for into the glb `g`."""
    names = [b['name'] for b in bones]
    parent = [names.index(b['parent']) if b['parent'] else -1 for b in bones]
    sources = {}
    for mv in R.get('moves', []):
        path = os.path.join(D, mv['file'])
        if path not in sources:
            sources[path] = Source(path)
        src = sources[path]
        if mv['clip'] not in src.clips:
            print('no clip', mv['clip'], 'in', mv['file'])
            continue
        span = (mv['from'], mv['to']) if 'from' in mv else None
        times, q, hips, root = retarget_clip(src, mv['clip'], names, parent, world, mv.get('reference', 'A_TPose'),
                                             fps=mv.get('fps', 30.0), span=span)
        if 'hands_from' in mv:
            # a capture without fingers borrows a grip: each finger bone's turn from another clip's first frame
            hf = mv['hands_from']
            hpath = os.path.join(D, hf['file'])
            if hpath not in sources:
                sources[hpath] = Source(hpath)
            _, hq, _, _ = retarget_clip(sources[hpath], hf['clip'], names, parent, world, hf.get('reference', 'A_TPose'),
                                        span=(hf.get('at', 0.0), hf.get('at', 0.0) + 0.05))
            for i, n in enumerate(names):
                if n.split('_')[0] in ('thumb', 'index', 'middle', 'ring', 'pinky'):
                    q[:, i] = hq[0, i]
        tacc = g.accessor(times.astype(np.float32).reshape(-1, 1), 'SCALAR', minmax=True)
        samplers, channels = [], []
        for i in range(len(names)):
            samplers.append(dict(input=tacc, output=g.accessor(q[:, i].astype(np.float32), 'VEC4'), interpolation='LINEAR'))
            channels.append(dict(sampler=len(samplers) - 1, target=dict(node=joint_nodes[i], path='rotation')))
        pi, ri = names.index('pelvis'), names.index('Root')
        samplers.append(dict(input=tacc, output=g.accessor(hips.astype(np.float32), 'VEC3'), interpolation='LINEAR'))
        channels.append(dict(sampler=len(samplers) - 1, target=dict(node=joint_nodes[pi], path='translation')))
        if mv.get('travel', False):
            samplers.append(dict(input=tacc, output=g.accessor(root.astype(np.float32), 'VEC3'), interpolation='LINEAR'))
            channels.append(dict(sampler=len(samplers) - 1, target=dict(node=joint_nodes[ri], path='translation')))
        g.j['animations'].append(dict(name=mv['name'], samplers=samplers, channels=channels))
        mv['_q'] = q
        print('move', mv['name'], f'{times[-1]:.2f}s', len(times), 'frames')
