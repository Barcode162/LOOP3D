"""Real motion capture from the CMU Graphics Lab Motion Capture Database (mocap.cs.cmu.edu; free to include in
products, never to resell as data) turned into a .glb the retargeter reads: the subject's skeleton from its .asf as
nodes, each take (.amc) as an animation. The skeleton's rest pose (all angles zero) is the T-pose the retargeter
matches against.

  python3 tools/human/cmu_to_glb.py 02.asf out.glb 02_07.amc 02_08.amc ...
"""
import os, sys
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gltf_write import Glb  # noqa: E402
from retarget import quat_from_matrix  # noqa: E402


def euler(ax, ay, az, order='XYZ'):
    c = {'X': lambda a: np.array([[1, 0, 0], [0, np.cos(a), -np.sin(a)], [0, np.sin(a), np.cos(a)]]),
         'Y': lambda a: np.array([[np.cos(a), 0, np.sin(a)], [0, 1, 0], [-np.sin(a), 0, np.cos(a)]]),
         'Z': lambda a: np.array([[np.cos(a), -np.sin(a), 0], [np.sin(a), np.cos(a), 0], [0, 0, 1]])}
    ang = {'X': ax, 'Y': ay, 'Z': az}
    M = np.eye(3)
    for k in order:  # the first axis turns first (Acclaim)
        M = c[k](ang[k]) @ M
    return M


def read_asf(path):
    bones, hier = {}, {}
    unit = 1.0
    sec = None
    cur = None
    root_order = ['TX', 'TY', 'TZ', 'RX', 'RY', 'RZ']
    root_axis = 'XYZ'
    for line in open(path):
        s = line.strip()
        if not s or s.startswith('#'):
            continue
        if s.startswith(':'):
            sec = s.split()[0]
            continue
        p = s.split()
        if sec == ':units' and p[0] == 'length':
            unit = float(p[1])
        elif sec == ':root':
            if p[0] == 'order':
                root_order = p[1:]
            elif p[0] == 'axis':
                root_axis = p[1]
        elif sec == ':bonedata':
            if p[0] == 'begin':
                cur = dict(dof=[], axis=np.zeros(3), order='XYZ')
            elif p[0] == 'end':
                bones[cur['name']] = cur
            elif p[0] == 'name':
                cur['name'] = p[1]
            elif p[0] == 'direction':
                cur['dir'] = np.array([float(x) for x in p[1:4]])
            elif p[0] == 'length':
                cur['len'] = float(p[1])
            elif p[0] == 'axis':
                cur['axis'] = np.radians([float(x) for x in p[1:4]])
                cur['order'] = p[4] if len(p) > 4 else 'XYZ'
            elif p[0] == 'dof':
                cur['dof'] = [d.lower() for d in p[1:]]
        elif sec == ':hierarchy':
            if p[0] in ('begin', 'end'):
                continue
            hier[p[0]] = p[1:]
    # metres: Acclaim lengths are inches times `unit`
    k = 0.0254 / unit
    for b in bones.values():
        b['len'] *= k
    return bones, hier, k, root_order, root_axis


def read_amc(path):
    frames, cur = [], None
    for line in open(path):
        s = line.strip()
        if not s or s.startswith('#') or s.startswith(':'):
            continue
        p = s.split()
        if len(p) == 1 and p[0].isdigit():
            cur = {}
            frames.append(cur)
        elif cur is not None:
            cur[p[0]] = [float(x) for x in p[1:]]
    return frames


def convert(asf, amcs, out, fps=120.0, step=4):
    bones, hier, k, root_order, root_axis = read_asf(asf)
    order, parent = ['root'], {'root': None}
    i = 0
    while i < len(order):
        for c in hier.get(order[i], []):
            parent[c] = order[i]
            order.append(c)
        i += 1
    # rest: every node's frame is the world's; a bone's node sits where its parent bone ends
    start = {'root': np.zeros(3)}
    tip = {'root': np.zeros(3)}
    for n in order[1:]:
        start[n] = tip[parent[n]]
        tip[n] = start[n] + bones[n]['dir'] * bones[n]['len']
    g = Glb()
    idx = {}
    for n in order:
        t = start[n] - (start[parent[n]] if parent[n] else 0)
        idx[n] = g.node(dict(name=n, translation=[float(x) for x in t]), root=parent[n] is None)
    for n in order:
        kids = [idx[c] for c in order if parent.get(c) == n]
        if kids:
            g.j['nodes'][idx[n]]['children'] = kids
    for amc in amcs:
        frames = read_amc(amc)[::step]
        F = len(frames)
        times = np.arange(F) * (step / fps)
        rot = {n: np.zeros((F, 4)) for n in order}
        root_t = np.zeros((F, 3))
        for f, fr in enumerate(frames):
            W = {}
            v = dict(zip([o.lower() for o in root_order], fr['root']))
            root_t[f] = np.array([v.get('tx', 0), v.get('ty', 0), v.get('tz', 0)]) * k
            W['root'] = euler(*np.radians([v.get('rx', 0), v.get('ry', 0), v.get('rz', 0)]), order=root_axis)
            for n in order[1:]:
                b = bones[n]
                vals = dict(zip(b['dof'], fr.get(n, [0.0] * len(b['dof']))))
                C = euler(*b['axis'], order=b['order'])
                R = euler(*np.radians([vals.get('rx', 0), vals.get('ry', 0), vals.get('rz', 0)]), order='XYZ')
                W[n] = W[parent[n]] @ C @ R @ C.T
            for n in order:
                L = W[parent[n]].T @ W[n] if parent[n] else W[n]
                rot[n][f] = quat_from_matrix(L)
        for n in order:
            q = rot[n]
            for f in range(1, F):
                if np.dot(q[f], q[f - 1]) < 0:
                    q[f] *= -1
        tacc = g.accessor(times.astype(np.float32).reshape(-1, 1), 'SCALAR', minmax=True)
        samplers, channels = [], []
        for n in order:
            samplers.append(dict(input=tacc, output=g.accessor(rot[n].astype(np.float32), 'VEC4'), interpolation='LINEAR'))
            channels.append(dict(sampler=len(samplers) - 1, target=dict(node=idx[n], path='rotation')))
        samplers.append(dict(input=tacc, output=g.accessor(root_t.astype(np.float32), 'VEC3'), interpolation='LINEAR'))
        channels.append(dict(sampler=len(samplers) - 1, target=dict(node=idx['root'], path='translation')))
        g.j['animations'].append(dict(name=os.path.basename(amc).replace('.amc', ''), samplers=samplers, channels=channels))
        print(os.path.basename(amc), F, 'frames', f'{times[-1]:.1f}s')
    g.save(out)


if __name__ == '__main__':
    convert(sys.argv[1], sys.argv[3:], sys.argv[2])
