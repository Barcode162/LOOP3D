"""Catmull-Clark subdivision of an all-quad mesh, one level: the smooth surface a modeller's cage stands for.
Points and their per-point numbers (bone pulls) follow the smooth rules (boundaries kept as curves); the picture
coordinates are face-varying and follow the linear rule, so the skin pictures stay where they were painted."""
import numpy as np


def catmull_clark(pts, quads, quad_uv, uvs, point_attrs=()):
    pts = np.asarray(pts, np.float64)
    quads = np.asarray(quads, np.int64)
    V, F = len(pts), len(quads)
    # edges
    e = np.stack([quads, np.roll(quads, -1, axis=1)], axis=2).reshape(-1, 2)  # (F*4, 2): edge k of face f at f*4+k
    key = np.sort(e, axis=1)
    uniq, einv = np.unique(key, axis=0, return_inverse=True)
    einv = einv.reshape(-1)
    E = len(uniq)
    face_of = np.repeat(np.arange(F), 4)
    efaces = np.full((E, 2), -1, np.int64)
    cnt = np.zeros(E, np.int64)
    for i, ei in enumerate(einv):
        efaces[ei, cnt[ei]] = face_of[i]
        cnt[ei] += 1
    boundary_e = cnt == 1

    def smooth(values):
        values = np.asarray(values, np.float64)
        fp = values[quads].mean(axis=1)
        mid = values[uniq].mean(axis=1)
        ep = mid.copy()
        inner = ~boundary_e
        ep[inner] = (values[uniq[inner, 0]] + values[uniq[inner, 1]] + fp[efaces[inner, 0]] + fp[efaces[inner, 1]]) / 4
        # vertex points
        val = np.zeros(V)
        Fsum = np.zeros_like(values)
        Rsum = np.zeros_like(values)
        nf = np.zeros(V)
        for k in range(4):
            np.add.at(Fsum, quads[:, k], fp)
            np.add.at(nf, quads[:, k], 1)
        for k in range(2):
            np.add.at(Rsum, uniq[:, k], mid)
            np.add.at(val, uniq[:, k], 1)
        n = np.maximum(val, 1)[:, None]
        vp = (Fsum / np.maximum(nf, 1)[:, None] + 2 * Rsum / n + (n - 3) * values) / n
        # boundary points: 3/4 itself, 1/8 each boundary neighbour
        bsum = np.zeros_like(values)
        bcnt = np.zeros(V)
        be = uniq[boundary_e]
        np.add.at(bsum, be[:, 0], values[be[:, 1]])
        np.add.at(bsum, be[:, 1], values[be[:, 0]])
        np.add.at(bcnt, be[:, 0], 1)
        np.add.at(bcnt, be[:, 1], 1)
        onb = bcnt >= 2
        vp[onb] = 0.75 * values[onb] + 0.125 * bsum[onb] / (bcnt[onb][:, None] / 2)
        return np.concatenate([vp, fp, ep])

    new_pts = smooth(pts)
    new_attrs = [smooth(a) for a in point_attrs]
    # faces: v0 e01 f e30 ...
    fidx = V + np.arange(F)
    eidx = V + F + einv.reshape(F, 4)  # edge k of face f: (q[k], q[k+1])
    nq = []
    for k in range(4):
        nq.append(np.stack([quads[:, k], eidx[:, k], fidx, eidx[:, (k + 3) % 4]], axis=1))
    new_quads = np.stack(nq, axis=1).reshape(-1, 4)
    # face-varying uvs, linear
    quad_uv = np.asarray(quad_uv, np.int64)
    T = len(uvs)
    ue = np.stack([quad_uv, np.roll(quad_uv, -1, axis=1)], axis=2).reshape(-1, 2)
    ukey = np.sort(ue, axis=1)
    uuniq, uinv = np.unique(ukey, axis=0, return_inverse=True)
    uinv = uinv.reshape(F, 4)
    uv_face = uvs[quad_uv].mean(axis=1)
    uv_edge = uvs[uuniq].mean(axis=1)
    new_uvs = np.concatenate([uvs, uv_face, uv_edge])
    ufidx = T + np.arange(F)
    ueidx = T + F + uinv
    nu = []
    for k in range(4):
        nu.append(np.stack([quad_uv[:, k], ueidx[:, k], ufidx, ueidx[:, (k + 3) % 4]], axis=1))
    new_quad_uv = np.stack(nu, axis=1).reshape(-1, 4)
    return new_pts, new_quads, new_quad_uv, new_uvs, new_attrs
