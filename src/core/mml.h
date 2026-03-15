//
// Created by divmone on 2/1/2026.
//

#pragma once

#include <cmath>
#include <cstring>
#include <immintrin.h>

namespace mml {

    struct vec4;

    struct vec3 {
        float x{0.0f}, y{0.0f}, z{0.0f};

        vec3() = default;

        vec3(float x, float y, float z) : x(x), y(y), z(z) {}

        vec3(float scalar) : x(scalar), y(scalar), z(scalar) {}
        explicit vec3(const vec4& v);

        vec3 &operator*=(const vec3 &vec) {
            x *= vec.x; y *= vec.y; z *= vec.z;
            return *this;
        }

        vec3 &operator+=(const vec3 &vec) {
            x += vec.x; y += vec.y; z += vec.z;
            return *this;
        }

        vec3 &operator-=(const vec3 &vec) {
            x -= vec.x; y -= vec.y; z -= vec.z;
            return *this;
        }

        vec3 &operator=(const vec3 &vec) = default;

        vec3 operator/(float dx) const {
            return {x / dx, y / dx, z / dx};
        }
    };

    inline vec3 operator+(const vec3 &l, const vec3 &r) { return {l.x+r.x, l.y+r.y, l.z+r.z}; }
    inline vec3 operator-(const vec3 &l, const vec3 &r) { return {l.x-r.x, l.y-r.y, l.z-r.z}; }
    inline vec3 operator*(const vec3 &l, const vec3 &r) { return {l.x*r.x, l.y*r.y, l.z*r.z}; }
    inline vec3 operator*(const vec3 &v, float s)       { return {v.x*s,   v.y*s,   v.z*s};   }
    inline vec3 operator*(float s, const vec3 &v)       { return {v.x*s,   v.y*s,   v.z*s};   }

    inline float dot(const vec3 &l, const vec3 &r) {
        return l.x*r.x + l.y*r.y + l.z*r.z;
    }

    inline vec3 cross(const vec3 &a, const vec3 &b) {
        return {
            a.y*b.z - a.z*b.y,
            a.z*b.x - a.x*b.z,
            a.x*b.y - a.y*b.x
        };
    }

    inline vec3 normalize(const vec3 &vec) {
        float len = std::sqrt(vec.x*vec.x + vec.y*vec.y + vec.z*vec.z);
        if (len < 1e-8f) return {0.0f, 0.0f, 0.0f};
        float inv = 1.0f / len;
        return {vec.x*inv, vec.y*inv, vec.z*inv};
    }

    inline vec3 fastNormalize(const vec3 &v) {
        float lenSq = v.x*v.x + v.y*v.y + v.z*v.z;
        __m128 r = _mm_set_ss(lenSq);
        r = _mm_rsqrt_ss(r);
        float invLen = _mm_cvtss_f32(r);
        invLen *= 1.5f - 0.5f * lenSq * invLen * invLen;
        return {v.x * invLen, v.y * invLen, v.z * invLen};
    }


    struct vec2 {
        float x{0.0f}, y{0.0f};

        vec2() = default;

        vec2(float x, float y) : x(x), y(y){}

        vec2(float scalar) : x(scalar), y(scalar){}

        vec2 &operator*=(const vec2 &vec) {
            x *= vec.x; y *= vec.y;
            return *this;
        }

        vec2 &operator+=(const vec2 &vec) {
            x += vec.x; y += vec.y;
            return *this;
        }

        vec2 &operator-=(const vec2 &vec) {
            x -= vec.x; y -= vec.y;
            return *this;
        }

        vec2 &operator=(const vec2 &vec) = default;

        vec2 operator/(float dx) const {
            return {x / dx, y / dx};
        }
    };

    inline vec2 operator+(const vec2 &l, const vec2 &r) { return {l.x+r.x, l.y+r.y}; }
    inline vec2 operator-(const vec2 &l, const vec2 &r) { return {l.x-r.x, l.y-r.y}; }
    inline vec2 operator*(const vec2 &l, const vec2 &r) { return {l.x*r.x, l.y*r.y}; }
    inline vec2 operator*(const vec2 &v, float s)       { return {v.x*s,   v.y*s};   }
    inline vec2 operator*(float s, const vec2 &v)       { return {v.x*s,   v.y*s};   }

    inline float dot(const vec2 &l, const vec2 &r) {
        return l.x*r.x + l.y*r.y;
    }

    inline vec2 normalize(const vec2 &vec) {
        float len = std::sqrt(vec.x*vec.x + vec.y*vec.y);
        if (len < 1e-8f) return {0.0f, 0.0f};
        float inv = 1.0f / len;
        return {vec.x*inv, vec.y*inv};
    }

    struct mat4 {
        float m[4][4]{};

        mat4() = default;

        mat4(float scalar) {
            std::memset(m, 0, sizeof(m));
            m[0][0] = m[1][1] = m[2][2] = m[3][3] = scalar;
        }

        mat4 transpose() const {
            mat4 result;
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    result.m[i][j] = m[j][i];
            return result;
        }

        inline mat4 operator*(const mat4 &mat) const {
            mat4 result{};
            mat4 transposed = mat.transpose();

            for (int i = 0; i < 4; i++) {
                __m128 row = _mm_loadu_ps(m[i]);

                for (int j = 0; j < 4; j++) {
                    __m128 col = _mm_loadu_ps(transposed.m[j]);

                    // SSE2 dot product
                    __m128 mul = _mm_mul_ps(row, col);
                    __m128 shuf = _mm_shuffle_ps(mul, mul, _MM_SHUFFLE(2, 3, 0, 1));
                    __m128 sum = _mm_add_ps(mul, shuf);
                    shuf = _mm_shuffle_ps(sum, sum, _MM_SHUFFLE(1, 0, 3, 2));
                    __m128 dot = _mm_add_ps(sum, shuf);

                    result.m[i][j] = _mm_cvtss_f32(dot);
                }
            }
            return result;
        }
    };

    struct vec4 {
        float x{0.0f}, y{0.0f}, z{0.0f}, w{0.0f};

        vec4() = default;
        vec4(const vec3 &v, float w) : x(v.x), y(v.y), z(v.z), w(w) {}
        vec4(float scalar) : x(scalar), y(scalar), z(scalar), w(scalar) {}
        vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}


    };

    inline vec4 operator*(const mat4 &mat, const vec4 &v) {
        return {
            mat.m[0][0]*v.x + mat.m[0][1]*v.y + mat.m[0][2]*v.z + mat.m[0][3]*v.w,
            mat.m[1][0]*v.x + mat.m[1][1]*v.y + mat.m[1][2]*v.z + mat.m[1][3]*v.w,
            mat.m[2][0]*v.x + mat.m[2][1]*v.y + mat.m[2][2]*v.z + mat.m[2][3]*v.w,
            mat.m[3][0]*v.x + mat.m[3][1]*v.y + mat.m[3][2]*v.z + mat.m[3][3]*v.w
        };
    }

    inline mat4 lookAt(const vec3 &eye, const vec3 &target, const vec3 &up) {
        vec3 zAxis = normalize(eye - target);
        vec3 xAxis = normalize(cross(up, zAxis));
        vec3 yAxis = cross(zAxis, xAxis);

        mat4 mat(0.0f);
        mat.m[0][0] = xAxis.x; mat.m[0][1] = xAxis.y; mat.m[0][2] = xAxis.z; mat.m[0][3] = -dot(xAxis, eye);
        mat.m[1][0] = yAxis.x; mat.m[1][1] = yAxis.y; mat.m[1][2] = yAxis.z; mat.m[1][3] = -dot(yAxis, eye);
        mat.m[2][0] = zAxis.x; mat.m[2][1] = zAxis.y; mat.m[2][2] = zAxis.z; mat.m[2][3] = -dot(zAxis, eye);
        mat.m[3][0] = 0.0f;    mat.m[3][1] = 0.0f;    mat.m[3][2] = 0.0f;    mat.m[3][3] = 1.0f;
        return mat;
    }

    inline mat4 projection(float fov, float aspect, float zNear, float zFar) {
        float g = 1.0f / std::tan(fov / 2.0f);
        float k = zFar / (zFar - zNear);

        mat4 result(0.0f);
        result.m[0][0] = g / aspect;
        result.m[1][1] = g;
        result.m[2][2] = k;
        result.m[2][3] = -zNear * k;
        result.m[3][2] = 1.0f;
        return result;
    }

    inline mat4 viewport(int width, int height, float xMin, float yMin) {
        float w = static_cast<float>(width);
        float h = static_cast<float>(height);

        mat4 mat(1.0f);
        mat.m[0][0] = w / 2.0f;
        mat.m[0][3] = xMin + (w / 2.0f);
        mat.m[1][1] = -h / 2.0f;
        mat.m[1][3] = yMin + (h / 2.0f);
        return mat;
    }

    inline mat4 rotationX(float angle) {
        float c = std::cos(angle), s = std::sin(angle);
        mat4 mat(1.0f);
        mat.m[1][1] = c; mat.m[1][2] = -s;
        mat.m[2][1] = s; mat.m[2][2] =  c;
        return mat;
    }

    inline mat4 rotationY(float angle) {
        float c = std::cos(angle), s = std::sin(angle);
        mat4 mat(1.0f);
        mat.m[0][0] =  c; mat.m[0][2] = s;
        mat.m[2][0] = -s; mat.m[2][2] = c;
        return mat;
    }

    inline mat4 rotationZ(float angle) {
        float c = std::cos(angle), s = std::sin(angle);
        mat4 mat(1.0f);
        mat.m[0][0] =  c; mat.m[0][1] = -s;
        mat.m[1][0] =  s; mat.m[1][1] =  c;
        return mat;
    }

    inline mat4 translate(const vec3 &vec) {
        mat4 mat(1.0f);
        mat.m[0][3] = vec.x;
        mat.m[1][3] = vec.y;
        mat.m[2][3] = vec.z;
        return mat;
    }

    inline mat4 scale(const vec3 &vec) {
        mat4 mat(1.0f);
        mat.m[0][0] = vec.x;
        mat.m[1][1] = vec.y;
        mat.m[2][2] = vec.z;
        return mat;
    }

    constexpr float radians(float angle) {
        return angle * 0.0174532925199432957692369076848861271f;
    }

    inline vec3::vec3(const vec4& v) : x(v.x), y(v.y), z(v.z) {}
}