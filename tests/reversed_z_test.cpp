// WG3: the live camera's depth, reversed with no far plane (Mat4::perspectiveReversedInfinite).
#include <cmath>
#include <cstring>

#include "tests/test.h"

using namespace loop;

namespace {
// the depth a point at `dist` metres straight ahead lands on, as the GPU stores it (a 32-bit float)
float depthAt(const Mat4& vp, float dist) {
  const Vec4 c = vp * Vec4(0, 0, -dist, 1);
  return c.z / c.w;
}
// how many float steps apart two depths are
int64_t stepsApart(float a, float b) {
  int32_t ia, ib;
  std::memcpy(&ia, &a, 4), std::memcpy(&ib, &b, 4);
  return std::llabs(static_cast<int64_t>(ia) - ib);
}
}  // namespace

TEST(reversed_z_near_is_one_far_is_zero) {
  const Mat4 p = Mat4::perspectiveReversedInfinite(radians(60), 16.0f / 9.0f, 0.05f);
  CHECK_NEAR(depthAt(p, 0.05f), 1.0f, 1e-6);
  CHECK_NEAR(depthAt(p, 1e6f), 0.0f, 1e-6);
  CHECK(depthAt(p, 10) > depthAt(p, 11));  // nearer is greater
  CHECK(depthAt(p, 1e7f) > 0.0f);          // nothing is clipped at a distance
}

TEST(reversed_z_tells_far_hills_apart) {
  // two hills 4 km off, half a metre apart: standard depth to a 4 km far plane gives them the same depth
  // (its step there is about 19 m); reversed depth keeps them many steps apart (the flicker goes)
  const Mat4 old = Mat4::perspective(radians(60), 1, 0.05f, 4000);
  const Mat4 rev = Mat4::perspectiveReversedInfinite(radians(60), 1, 0.05f);
  CHECK(stepsApart(depthAt(old, 3990.0f), depthAt(old, 3990.5f)) == 0);
  CHECK(stepsApart(depthAt(rev, 3990.0f), depthAt(rev, 3990.5f)) > 100);
}

TEST(reversed_z_frustum_has_no_far_plane) {
  const Mat4 vp = Mat4::perspectiveReversedInfinite(radians(60), 1, 0.1f) * Mat4::lookAt({0, 0, 0}, {0, 0, -1}, {0, 1, 0});
  const Frustum f = Frustum::fromViewProj(vp);
  for (const Plane& pl : f.p) CHECK(std::isfinite(pl.n.x) && std::isfinite(pl.d));
  CHECK(f.visible(AABB({-1, -1, -11}, {1, 1, -9})));
  CHECK(f.visible(AABB({-1, -1, -100001}, {1, 1, -99999})));  // a mountain 100 km off is still in view
  CHECK(!f.visible(AABB({-1, -1, 9}, {1, 1, 11})));           // behind the eye is not
  CHECK(!f.visible(AABB({50, -1, -11}, {52, 1, -9})));        // nor off to the side
  // and its inverse brings a pixel's depth back to the right point
  const Mat4 inv = vp.inverse();
  const Vec4 w = inv * Vec4(0, 0, depthAt(vp, 25.0f), 1);
  CHECK_NEAR(w.z / w.w, -25.0f, 1e-3);
}
