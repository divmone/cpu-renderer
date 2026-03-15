//
// Created by divmone on 2/2/2026.
// Optimized version
//

#include "AssetsManager.h"

#include <fstream>
#include <iostream>
#include <vector>
#include <stdexcept>

#define STB_IMAGE_IMPLEMENTATION
#include "utils/stb_image.h"
#include <windows.h>

static inline void skipSpaces(const char*& p) {
    while (*p == ' ' || *p == '\t') p++;
}

static inline float parseFloat(const char*& p) {
    skipSpaces(p);
    float sign = 1.0f;
    if (*p == '-') { sign = -1.0f; p++; }
    else if (*p == '+') { p++; }

    float result = 0.0f;
    while (*p >= '0' && *p <= '9')
        result = result * 10.0f + (float)(*p++ - '0');

    if (*p == '.') {
        p++;
        float frac = 0.1f;
        while (*p >= '0' && *p <= '9') {
            result += (float)(*p++ - '0') * frac;
            frac *= 0.1f;
        }
    }

    if (*p == 'e' || *p == 'E') {
        p++;
        float esign = 1.0f;
        if (*p == '-') { esign = -1.0f; p++; }
        else if (*p == '+') { p++; }
        float exp = 0.0f;
        while (*p >= '0' && *p <= '9')
            exp = exp * 10.0f + (float)(*p++ - '0');
        float pw = 1.0f;
        int ie = (int)exp;
        for (int i = 0; i < ie; i++) pw *= 10.0f;
        result = (esign > 0) ? result * pw : result / pw;
    }

    return result * sign;
}

static inline unsigned int parseUint(const char*& p) {
    skipSpaces(p);
    unsigned int result = 0;
    while (*p >= '0' && *p <= '9')
        result = result * 10u + (unsigned int)(*p++ - '0');
    return result;
}

static inline void parseFaceVertex(const char*& p, unsigned& v, unsigned& vt, unsigned& vn) {
    v  = parseUint(p);
    vt = 0;
    vn = 0;
    if (*p == '/') {
        p++;
        if (*p != '/') vt = parseUint(p);
        if (*p == '/') { p++; vn = parseUint(p); }
    }
}

SceneData AssetsManager::load(const std::string &path) {
    nlohmann::json j = nlohmann::json::parse(std::ifstream(path));
    SceneData data;
    for (auto& obj: j["objects"]) {
        auto pos = obj["position"];
        data.objects.push_back({obj["name"],
            obj["model"], obj["diffuse"], obj["normal"], {pos[0], pos[1], pos[2]}});
    }

    return data;
}

std::shared_ptr<Model> AssetsManager::loadOBJ(const std::string& pathToFile) {

    std::ifstream file(pathToFile, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        MessageBox(NULL, "File not found", "Error", MB_OK);
        throw std::runtime_error("file not found: " + pathToFile);
    }

    const size_t fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0);

    std::vector<char> buf(fileSize + 1);
    file.read(buf.data(), fileSize);
    buf[fileSize] = '\0';
    file.close();

    std::vector<Vertex>   vertices;
    std::vector<Index>    indices;
    std::vector<TexCoord> texCoords;
    vertices.reserve(fileSize / 32);
    indices.reserve(fileSize / 32);
    texCoords.reserve(fileSize / 32);

    const char* cur = buf.data();
    const char* end = buf.data() + fileSize;

    while (cur < end) {
        while (cur < end && (*cur == ' ' || *cur == '\t')) cur++;

        if (cur >= end) break;

        const char c0 = cur[0];
        const char c1 = (cur + 1 < end) ? cur[1] : '\0';

        if (c0 == '#') {
        } else if (c0 == 'v' && c1 == ' ') {
            cur += 2;
            Vertex vertex{{0}, {0}};
            vertex.pos.x = parseFloat(cur);
            vertex.pos.y = parseFloat(cur);
            vertex.pos.z = parseFloat(cur);
            vertices.push_back(vertex);
        } else if (c0 == 'v' && c1 == 't') {
            cur += 2;
            TexCoord vt{};
            vt.x = parseFloat(cur);
            vt.y = parseFloat(cur);
            texCoords.push_back(vt);
        } else if (c0 == 'f' && c1 == ' ') {
            cur += 2;
            skipSpaces(cur);

            unsigned v1,vt1,vn1, v2,vt2,vn2, v3,vt3,vn3;
            parseFaceVertex(cur, v1, vt1, vn1);
            parseFaceVertex(cur, v2, vt2, vn2);
            parseFaceVertex(cur, v3, vt3, vn3);

            Index i1{}, i2{}, i3{};

            i1.v = v1 - 1;  i1.vt = (vt1 > 0) ? vt1 - 1 : 0;  i1.vn = (vn1 > 0) ? vn1 - 1 : 0;
            i2.v = v2 - 1;  i2.vt = (vt2 > 0) ? vt2 - 1 : 0;  i2.vn = (vn2 > 0) ? vn2 - 1 : 0;
            i3.v = v3 - 1;  i3.vt = (vt3 > 0) ? vt3 - 1 : 0;  i3.vn = (vn3 > 0) ? vn3 - 1 : 0;

            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }

        while (cur < end && *cur != '\n') cur++;
        if (cur < end) cur++;
    }

    vertices.shrink_to_fit();
    indices.shrink_to_fit();
    texCoords.shrink_to_fit();

    return std::make_shared<Model>(vertices, indices, texCoords);
}


std::unique_ptr<Texture> AssetsManager::loadTexture(
    const std::string &pathToFile) {
    int width = 0, height = 0, channels = 0;

    unsigned char* img = stbi_load(pathToFile.c_str(), &width, &height, &channels, 0);

    if (img == nullptr) {
        MessageBox(NULL, pathToFile.c_str(), "Texture not found", MB_OK);
        throw std::runtime_error("stbi_load failed: " + pathToFile);
    }

    return std::make_unique<Texture>(img, width, height, channels);
}