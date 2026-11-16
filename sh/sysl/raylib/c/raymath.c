/* raymath's functions, given symbols.
 *
 * raymath.h is a header of `inline` functions, and C99's plain `inline` emits no out-of-line
 * definition, so nothing links against them until one translation unit asks for one.
 * RAYMATH_IMPLEMENTATION is the header's own switch for that: each function becomes an
 * `extern inline` definition, which is a symbol. This file is that translation unit. raylib.h
 * comes first so that raymath reuses its Vector2, Vector3, Vector4, Matrix and Quaternion rather
 * than declaring its own. */
#include "raylib.h"
#define RAYMATH_IMPLEMENTATION
#include "raymath.h"
