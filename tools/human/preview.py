"""A quick look without the engine: a small software rasterizer that draws a mesh (shaded clay, or with its colour
picture) into a PNG, so a body can be checked while it is being built. Not a renderer of record: the engine's live
and film pictures are."""
import numpy as np
from PIL import Image


def look_at(eye, target, up=(0, 1, 0)):
    eye, target, up = map(lambda a: np.asarray(a, np.float64), (eye, target, up))
    f = target - eye
    f /= np.linalg.norm(f)
    r = np.cross(f, up)
    r /= np.linalg.norm(r)
    u = np.cross(r, f)
    return eye, r, u, f


def render(points, tris, eye, target, size=(600, 1000), fov=30.0, uvs=None, tex=None, normals=None,
           light=(0.5, 0.8, 0.6), base=(0.78, 0.62, 0.52), bg=(0.08, 0.08, 0.09), wire=False):
    W, H = size
    eye, r, u, f = look_at(eye, target)
    rel = points - eye
    x, y, z = rel @ r, rel @ u, rel @ f
    t = np.tan(np.radians(fov) / 2)
    sx = (x / (z * t) * (H / 2)) + W / 2
    sy = (-y / (z * t) * (H / 2)) + H / 2
    img = np.zeros((H, W, 3))
    img[:] = bg
    zbuf = np.full((H, W), np.inf)
    if normals is None:
        fn = np.cross(points[tris[:, 1]] - points[tris[:, 0]], points[tris[:, 2]] - points[tris[:, 0]])
        normals = np.zeros_like(points)
        for k in range(3):
            np.add.at(normals, tris[:, k], fn)
    nl = normals / np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-12)
    L = np.asarray(light, np.float64)
    L /= np.linalg.norm(L)
    texarr = np.asarray(tex, np.float64) / 255.0 if tex is not None else None
    for tri_i, (a, b, c) in enumerate(tris):
        if z[a] <= 0.01 or z[b] <= 0.01 or z[c] <= 0.01:
            continue
        x0, x1 = int(max(min(sx[a], sx[b], sx[c]), 0)), int(min(max(sx[a], sx[b], sx[c]) + 1, W))
        y0, y1 = int(max(min(sy[a], sy[b], sy[c]), 0)), int(min(max(sy[a], sy[b], sy[c]) + 1, H))
        if x0 >= x1 or y0 >= y1:
            continue
        px, py = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
        d = (sy[b] - sy[c]) * (sx[a] - sx[c]) + (sx[c] - sx[b]) * (sy[a] - sy[c])
        if abs(d) < 1e-12:
            continue
        w0 = ((sy[b] - sy[c]) * (px - sx[c]) + (sx[c] - sx[b]) * (py - sy[c])) / d
        w1 = ((sy[c] - sy[a]) * (px - sx[c]) + (sx[a] - sx[c]) * (py - sy[c])) / d
        w2 = 1 - w0 - w1
        m = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
        if not m.any():
            continue
        # perspective-correct depth and attributes
        iz = w0 / z[a] + w1 / z[b] + w2 / z[c]
        zz = 1 / iz
        sub = zbuf[y0:y1, x0:x1]
        m &= zz < sub
        if not m.any():
            continue
        p0, p1, p2 = w0 / z[a] * zz, w1 / z[b] * zz, w2 / z[c] * zz
        n = nl[a][None, None] * p0[..., None] + nl[b][None, None] * p1[..., None] + nl[c][None, None] * p2[..., None]
        n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-9)
        if texarr is not None and uvs is not None:
            uv = uvs[tri_i * 3 + 0][None, None] * p0[..., None] + uvs[tri_i * 3 + 1][None, None] * p1[..., None] + uvs[tri_i * 3 + 2][None, None] * p2[..., None]
            th, tw = texarr.shape[:2]
            tx = np.clip((uv[..., 0] % 1.0) * tw, 0, tw - 1).astype(int)
            ty = np.clip((1 - uv[..., 1] % 1.0) * th, 0, th - 1).astype(int)
            col = texarr[ty, tx, :3] ** 2.2
        else:
            col = np.asarray(base)[None, None]
        view = -(f[None, None])
        diff = np.clip((n * L).sum(-1), 0, 1)
        back = np.clip((n * np.array([-0.6, 0.3, -0.7])).sum(-1), 0, 1)
        rim = np.clip(1 - np.abs((n * view).sum(-1)), 0, 1) ** 3
        shade = 0.10 + 0.85 * diff[..., None] + 0.25 * back[..., None] * np.array([0.6, 0.7, 1.0]) + 0.25 * rim[..., None]
        out = col * shade
        sub[m] = zz[m]
        blk = img[y0:y1, x0:x1]
        blk[m] = out[m]
        if wire:
            edge = (np.minimum(np.minimum(w0, w1), w2) < 0.04) & m
            blk[edge] = blk[edge] * 0.35
    img = np.clip(img, 0, 1) ** (1 / 2.2)
    return Image.fromarray((img * 255).astype(np.uint8))
