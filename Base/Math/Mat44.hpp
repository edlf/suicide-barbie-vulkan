#ifndef NEWAGE_BASE_MATH_MAT44_HPP
#define NEWAGE_BASE_MATH_MAT44_HPP

#include "Lin.hpp"

// A 4x4 matrix for row vectors (v * M), stored row by row like the matrices of the exported scenes:
// the translation is in m[3][0..2]. Uploaded as is, GLSL reads it as the transposed column matrix, so M * v there.
struct Mat44
{
    float m[4][4];
};

struct Vec4
{
    float x, y, z, w;
};

Mat44 Mat44_identity();
Mat44 Mat44_scaling(float x, float y, float z);
Mat44 Mat44_translation(float x, float y, float z);
Mat44 Mat44_mul(Mat44 const &a, Mat44 const &b);
Mat44 Mat44_transpose(Mat44 const &a);
// the general inverse, the identity when a is singular
Mat44 Mat44_invert(Mat44 const &a);
// the inverse of a rotation and translation
Mat44 Mat44_invertOrthogonal(Mat44 const &a);
// left handed, depth from 0 at znear to 1 at zfar
Mat44 Mat44_perspectiveFov(float fovyRadians, float aspect, float znear, float zfar);

Vec3 Mat44_transformNormal(Vec3 const &v, Mat44 const &a);
Vec3 Mat44_transformCoord(Vec3 const &v, Mat44 const &a);
Vec3 Mat44_translationOf(Mat44 const &a);

#endif // NEWAGE_BASE_MATH_MAT44_HPP
