//
// Created by divmone on 2/22/2026.
//

#ifndef LAB1_RENDERAPI_H
#define LAB1_RENDERAPI_H

#include <compare>
#include <functional>

#include <cstdint>
#include "mml.h"


struct TexCoord: mml::vec2 {
    TexCoord() = default;
    TexCoord(const mml::vec2& v): vec2(v){}
    TexCoord(float x, float y): vec2(x, y){}
};


struct IntVertex2d {
    int x, y;
    float z{0.0f};
    float invZ{0.0f};
    TexCoord vtDivZ;

    mml::vec3 n;
    mml::vec3 pos;
    TexCoord vt;
    float w;

    IntVertex2d() = default;

    IntVertex2d(int x, int y, float z, const mml::vec3 &n,
                const mml::vec3 &p) : x(x), y(y), z(z), n(n), pos(p), w(0) {
    }


    IntVertex2d(int x, int y, float z, const mml::vec3 &n,
                const mml::vec3 &p, float w) : x(x), y(y), z(z), n(n), pos(p), w(w) {
    }

    IntVertex2d(int x, int y, float z, const mml::vec3 &n,
                const mml::vec3 &p, const TexCoord& t, float w) : x(x), y(y), z(z), n(n), pos(p), vt(t), w(w) {
    }

    IntVertex2d(int x, int y) : x(x), y(y) {
    }

    IntVertex2d &operator=(const IntVertex2d &) = default;

    auto operator<=>(const IntVertex2d &) const = default;
};

struct ZBuffer {
    float *data = nullptr;
    int width = 0;
    int height = 0;

    ZBuffer(int width_, int height_) : width(width_), height(height_) {
        data = new float[width * height];
    }

    ~ZBuffer() {
        delete[] data;
        data = nullptr;
    }

    float& operator[](const int idx) {
        return *(data + idx);
    }
};

struct Tile {
    int x, y, width, height;
};

struct AABB {
    int minX, minY, maxX, maxY;
};

struct Vertex {
    mml::vec3 pos;
    mml::vec3 normal;

    Vertex() = default;

    Vertex(float x, float y, float z) : pos(x, y, z) {
    }

    Vertex(const mml::vec3 &pos, const mml::vec3 &n) : pos(pos), normal(n) {
    }
};

struct Fragment {
    uint32_t color;
    mml::vec3 lightPos;
    mml::vec3 viewPos;
    float shininess;
    mml::vec3 n;
};

using FragmentShader = std::function<uint32_t(Fragment &)>;

struct EdgeData {
    float x;
    float z;
    mml::vec3 n;
    mml::vec3 pos;
    TexCoord vt;
    float invZ;
    TexCoord vtDivZ;
};


struct Edge {
    //vM - main
    //vA - addition
    Edge(const IntVertex2d& vM, const IntVertex2d& vA) {
        start.x = static_cast<float>(vM.x);
        start.z = vM.z;
        start.n = vM.n;
        start.pos = vM.pos;
        start.vt = vM.vt;
        start.invZ = vM.w;
        start.vtDivZ = vM.vt * vM.w;

        float dy = vM.y - vA.y;

        auto calcSlope = [dy](auto& field, auto v1, auto v2) {
            field = (v1 - v2) / dy;
        };

        slope.x = static_cast<float>(vM.x - vA.x) / dy;
        calcSlope(slope.z, vM.z, vA.z);
        calcSlope(slope.n, vM.n, vA.n);
        calcSlope(slope.vt, vM.vt, vA.vt);
        calcSlope(slope.pos, vM.pos, vA.pos);

        start.invZ = vM.w;
        calcSlope(slope.invZ,   vM.w,              vA.w);
        calcSlope(slope.vtDivZ, vM.vt * vM.w,     vA.vt * vA.w);;
    }

    void interpolate(int dir) {
        start.x += slope.x * static_cast<float>(dir);
        start.z += slope.z * static_cast<float>(dir);
        start.pos += slope.pos * static_cast<float>(dir);
        start.n += slope.n * static_cast<float>(dir);
        start.vt += slope.vt * static_cast<float>(dir);
        start.invZ += slope.invZ * static_cast<float>(dir);
        start.vtDivZ += slope.vtDivZ * static_cast<float>(dir);
    }

    EdgeData start, slope;
};

class RenderAPI {
};


struct Index {
    uint32_t v;
    uint32_t vn;
    uint32_t vt;
};


#endif //LAB1_RENDERAPI_H
