// WG1: the phone lab's cook gives the same checksum every time, and a different one for another seed.
#include "tests/test.h"
#include "web/lab/lab_cook.cpp"

TEST(lab_cook_is_repeatable) {
  const uint32_t a = lab_cook(65, 1), b = lab_cook(65, 1), c = lab_cook(65, 2);
  CHECK(a == b);
  CHECK(a != c);
}
