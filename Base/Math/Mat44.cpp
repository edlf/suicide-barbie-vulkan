#include "Mat44.hpp"

#include <math.h>

Mat44 Mat44_identity()
{
    return Mat44_scaling(1.0f, 1.0f, 1.0f);
}

Mat44 Mat44_scaling(float x, float y, float z)
{
    Mat44 r = {{{x, 0, 0, 0}, {0, y, 0, 0}, {0, 0, z, 0}, {0, 0, 0, 1}}};
    return r;
}

Mat44 Mat44_translation(float x, float y, float z)
{
    Mat44 r = Mat44_identity();
    r.m[3][0] = x;
    r.m[3][1] = y;
    r.m[3][2] = z;
    return r;
}

Mat44 Mat44_mul(Mat44 const &a, Mat44 const &b)
{
    Mat44 r;
    for (int row = 0; row < 4; ++row)
    {
        for (int column = 0; column < 4; ++column)
        {
            r.m[row][column] = a.m[row][0] * b.m[0][column] + a.m[row][1] * b.m[1][column] + a.m[row][2] * b.m[2][column] + a.m[row][3] * b.m[3][column];
        }
    }
    return r;
}

Mat44 Mat44_transpose(Mat44 const &a)
{
    Mat44 r;
    for (int row = 0; row < 4; ++row)
    {
        for (int column = 0; column < 4; ++column)
        {
            r.m[row][column] = a.m[column][row];
        }
    }
    return r;
}

// cofactor expansion over 2x2 sub determinants
Mat44 Mat44_invert(Mat44 const &a)
{
    float const *m = &a.m[0][0];
    float const s0 = m[0] * m[5] - m[4] * m[1];
    float const s1 = m[0] * m[6] - m[4] * m[2];
    float const s2 = m[0] * m[7] - m[4] * m[3];
    float const s3 = m[1] * m[6] - m[5] * m[2];
    float const s4 = m[1] * m[7] - m[5] * m[3];
    float const s5 = m[2] * m[7] - m[6] * m[3];
    float const c5 = m[10] * m[15] - m[14] * m[11];
    float const c4 = m[9] * m[15] - m[13] * m[11];
    float const c3 = m[9] * m[14] - m[13] * m[10];
    float const c2 = m[8] * m[15] - m[12] * m[11];
    float const c1 = m[8] * m[14] - m[12] * m[10];
    float const c0 = m[8] * m[13] - m[12] * m[9];

    float const determinant = s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0;
    if (determinant == 0.0f)
    {
        return Mat44_identity();
    }
    float const scale = 1.0f / determinant;

    Mat44 r;
    float *o = &r.m[0][0];
    o[0] = (m[5] * c5 - m[6] * c4 + m[7] * c3) * scale;
    o[1] = (-m[1] * c5 + m[2] * c4 - m[3] * c3) * scale;
    o[2] = (m[13] * s5 - m[14] * s4 + m[15] * s3) * scale;
    o[3] = (-m[9] * s5 + m[10] * s4 - m[11] * s3) * scale;
    o[4] = (-m[4] * c5 + m[6] * c2 - m[7] * c1) * scale;
    o[5] = (m[0] * c5 - m[2] * c2 + m[3] * c1) * scale;
    o[6] = (-m[12] * s5 + m[14] * s2 - m[15] * s1) * scale;
    o[7] = (m[8] * s5 - m[10] * s2 + m[11] * s1) * scale;
    o[8] = (m[4] * c4 - m[5] * c2 + m[7] * c0) * scale;
    o[9] = (-m[0] * c4 + m[1] * c2 - m[3] * c0) * scale;
    o[10] = (m[12] * s4 - m[13] * s2 + m[15] * s0) * scale;
    o[11] = (-m[8] * s4 + m[9] * s2 - m[11] * s0) * scale;
    o[12] = (-m[4] * c3 + m[5] * c1 - m[6] * c0) * scale;
    o[13] = (m[0] * c3 - m[1] * c1 + m[2] * c0) * scale;
    o[14] = (-m[12] * s3 + m[13] * s1 - m[14] * s0) * scale;
    o[15] = (m[8] * s3 - m[9] * s1 + m[10] * s0) * scale;
    return r;
}

Mat44 Mat44_invertOrthogonal(Mat44 const &a)
{
    Mat44 rotation = a;
    rotation.m[3][0] = rotation.m[3][1] = rotation.m[3][2] = 0.0f;
    Mat44 inverse = Mat44_transpose(rotation);
    Vec3 const moved = Mat44_transformNormal(Mat44_translationOf(a), inverse);
    inverse.m[3][0] = -moved.x;
    inverse.m[3][1] = -moved.y;
    inverse.m[3][2] = -moved.z;
    return inverse;
}

Mat44 Mat44_perspectiveFov(float fovyRadians, float aspect, float znear, float zfar)
{
    float const yScale = 1.0f / tanf(fovyRadians * 0.5f);
    float const xScale = yScale / aspect;
    float const depth = zfar / (zfar - znear);
    Mat44 r = {{{xScale, 0, 0, 0}, {0, yScale, 0, 0}, {0, 0, depth, 1}, {0, 0, -znear * depth, 0}}};
    return r;
}

Vec3 Mat44_transformNormal(Vec3 const &v, Mat44 const &a)
{
    Vec3 r;
    r.x = v.x * a.m[0][0] + v.y * a.m[1][0] + v.z * a.m[2][0];
    r.y = v.x * a.m[0][1] + v.y * a.m[1][1] + v.z * a.m[2][1];
    r.z = v.x * a.m[0][2] + v.y * a.m[1][2] + v.z * a.m[2][2];
    return r;
}

Vec3 Mat44_transformCoord(Vec3 const &v, Mat44 const &a)
{
    Vec3 r = Mat44_transformNormal(v, a);
    float const w = v.x * a.m[0][3] + v.y * a.m[1][3] + v.z * a.m[2][3] + a.m[3][3];
    r.x = (r.x + a.m[3][0]) / w;
    r.y = (r.y + a.m[3][1]) / w;
    r.z = (r.z + a.m[3][2]) / w;
    return r;
}

Vec3 Mat44_translationOf(Mat44 const &a)
{
    Vec3 r;
    r.x = a.m[3][0];
    r.y = a.m[3][1];
    r.z = a.m[3][2];
    return r;
}
