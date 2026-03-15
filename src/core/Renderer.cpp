    #include <memory>
#include "Renderer.h"
#include <iostream>

#include "Texture.h"

Renderer::Renderer(HWND hwnd, int width, int height,
                   std::shared_ptr<Camera> camera)
    : hwnd_(hwnd), width_(width), height_(height), camera(camera) {
    hdc_ = GetDC(hwnd_);
    memHdc_ = CreateCompatibleDC(hdc_);
    init();

    createTiles();
    createZBuffer();
}

Renderer::~Renderer() {
    if (hOldBitmap_) SelectObject(memHdc_, hOldBitmap_);
    if (hBitmap_) DeleteObject(hBitmap_);
    if (memHdc_) DeleteDC(memHdc_);
    ReleaseDC(hwnd_, hdc_);
}

void Renderer::init() {
    bitmapinfo_.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapinfo_.bmiHeader.biWidth = width_;
    bitmapinfo_.bmiHeader.biHeight = -height_;
    bitmapinfo_.bmiHeader.biPlanes = 1;
    bitmapinfo_.bmiHeader.biBitCount = 32;
    bitmapinfo_.bmiHeader.biCompression = BI_RGB;

    if (hBitmap_) {
        SelectObject(memHdc_, hOldBitmap_);
        DeleteObject(hBitmap_);
    }

    void *ptr = nullptr;
    hBitmap_ = CreateDIBSection(memHdc_, &bitmapinfo_, DIB_RGB_COLORS, &ptr,
                                nullptr, 0);

    pixels = static_cast<uint32_t *>(ptr);
    hOldBitmap_ = (HBITMAP) SelectObject(memHdc_, hBitmap_);

    initMatrices();
}

void Renderer::clearColor(uint32_t color) {
    std::fill(pixels, pixels + width_ * height_, color);
}

void Renderer::updateViewPort(int width, int height) {
    ts.wait();

    width_ = width;
    height_ = height;
    if (hOldBitmap_) SelectObject(memHdc_, hOldBitmap_);
    if (hBitmap_) {
        DeleteObject(hBitmap_);
        hBitmap_ = nullptr;
    }
    if (memHdc_) {
        DeleteDC(memHdc_);
        memHdc_ = nullptr;
    }
    hOldBitmap_ = nullptr;
    memHdc_ = CreateCompatibleDC(hdc_);
    init();
    createTiles();
    createZBuffer();
}

IntVertex2d Renderer::transformVertex(const Vertex &v, const mml::mat4 &model) {
    mml::vec4 temp = mvp * mml::vec4(v.pos, 1.0f);

    float invW = 1.0f / temp.w;

    auto worldPos = mml::vec3(model * mml::vec4(v.pos, 1.0f));

    auto worldNormal = mml::normalize(
        mml::vec3(model * mml::vec4(v.normal, 0.0f)));

    return {
        static_cast<int>(temp.x * invW),
        static_cast<int>(temp.y * invW),
        temp.z * invW,
        worldNormal,
        worldPos,
        invW
    };
}

void Renderer::beginRender() {
    clearColor(0x000000);
    clearZBuffer();
}

void Renderer::endRender() {
    BitBlt(
        hdc_,
        0, 0,
        width_,
        height_,
        memHdc_,
        0, 0,
        SRCCOPY
    );
}

void Renderer::setCamera(const std::shared_ptr<Camera> &cam) {
    camera = cam;
}

void Renderer::initMatrices() {
    float aspect = float(width_) / float(height_);
    projection = mml::projection(mml::radians(45.0f), aspect, 0.1, 10000.0);
    viewPort = mml::viewport(width_, height_, 0, 0);

    vp = viewPort * projection;
}

void Renderer::createTiles() {
    constexpr int TOTAL_TILES = TILES_X * TILES_Y;

    int tileWidth = width_ / TILES_X;
    int tileHeight = height_ / TILES_Y;

    for (int i = 0; i < TILES_X; i++) {
        for (int j = 0; j < TILES_Y; j++) {
            int index = j * TILES_X + i;
            tiles[index].x = tileWidth * i;
            tiles[index].y = tileHeight * j;
            tiles[index].width = tileWidth;
            tiles[index].height = tileHeight;
        }
    }
}

inline bool Renderer::fastClipping(int &x0, int &y0, int &x1, int &y1,
                                   int xMin, int yMin, int xMax, int yMax) {
    if (y0 < yMin || y0 >= yMax)
        return false;

    if (x0 > x1)
        std::swap(x0, x1);

    if (x1 < xMin || x0 > xMax)
        return false;

    x0 = std::max(x0, xMin);
    x1 = std::min(x1, xMax - 1);

    return x0 <= x1;
}

void Renderer::drawObject(const GameObject &obj) {
    const mml::mat4 vpc = vp * camera->getLookAt();
    const mml::mat4 model = obj.getModelMat();
    mvp = vpc * model;

    const auto &tex = obj.getTexture(TextureType::Diffuse);
    const auto &indices = obj.getModel().getIndices();
    const auto &vertices = obj.getModel().getVertices();
    const auto &texCoords = obj.getModel().getTexCoords();

    transformedVerts_.resize(vertices.size());
    size_t threadCount = ts.getThreadsCount();
    for (size_t t = 0; t < threadCount; t++) {
        size_t start = (t * vertices.size()) / threadCount;
        size_t end = ((t + 1) * vertices.size()) / threadCount;
        ts.async([&, start, end, model]() {
            for (size_t i = start; i < end; i++)
                transformedVerts_[i] = transformVertex(vertices[i], model);
        });
    }
    ts.wait();

    tileIndices_.resize(tiles.size());
    for (auto &ti : tileIndices_) ti.clear();

    for (size_t i = 0; i < indices.size(); i += 3) {
        const auto it0 = indices[i];
        auto it1 = indices[i + 1];
        auto it2 = indices[i + 2];

        const auto &v0 = transformedVerts_[it0.v];
        const auto &v1 = transformedVerts_[it1.v];
        const auto &v2 = transformedVerts_[it2.v];

        if (v0.z < 0.0f || v1.z < 0.0f || v2.z < 0.0f || v0.z > 1.0f || v1.z >
            1.0f || v2.z > 1.0f) continue;

        int area = (v1.x - v0.x) * (v2.y - v0.y) - (v2.x - v0.x) * (
                       v1.y - v0.y);
        if (area < 0) {
            continue;
        }

        AABB aabb;
        computeTriangleAABB(v0, v1, v2, aabb);

        if (aabb.maxX < 0 || aabb.minX >= width_ || aabb.maxY < 0 || aabb.minY >= height_)
            continue;

        for (int t = 0; t < (int)tiles.size(); t++) {
            if (testAABBTile(aabb, tiles[t])) {
                tileIndices_[t].emplace_back(i);
            }
        }
    }

    for (size_t i = 0; i < tiles.size(); i++) {
        ts.async([this, &indices, &texCoords, i, &tex]() {
            drawTile(indices, transformedVerts_, tiles[i], 0x55ffff,
                     tileIndices_[i], texCoords, tex);
        });
    }

    ts.wait();
}

void Renderer::drawTile(const std::vector<Index> &indices,
                        const std::vector<IntVertex2d> &transformedVerts,
                        const Tile &tile, uint32_t color,
                        const std::vector<uint32_t> &tileIndices, const
                        std::vector<TexCoord> &texCoords, const Texture &tex) {
    const mml::vec3 camPos = camera->getPosition();

    Fragment fragment{};
    fragment.color = color;
    fragment.lightPos = lightPos;
    fragment.viewPos = camPos;
    fragment.shininess = 128.0f;


    const bool hasTexCoords = !texCoords.empty();
    static const TexCoord zeroUV{0.0f, 0.0f};

    for (size_t i = 0; i < tileIndices.size(); i++) {
        uint32_t base = tileIndices[i];
        auto it0 = indices[base];
        auto it1 = indices[base + 1];
        auto it2 = indices[base + 2];

        const auto &v0 = transformedVerts[it0.v];
        const auto &v1 = transformedVerts[it1.v];
        const auto &v2 = transformedVerts[it2.v];

        if (mode) {
            mml::vec3 edge1 = v1.pos - v0.pos;
            mml::vec3 edge2 = v2.pos - v0.pos;
            fragment.n = mml::normalize(mml::cross(edge1, edge2));
        }

        const TexCoord &vt0 = (hasTexCoords && it0.vt < texCoords.size())
                                  ? texCoords[it0.vt]
                                  : zeroUV;
        const TexCoord &vt1 = (hasTexCoords && it1.vt < texCoords.size())
                                  ? texCoords[it1.vt]
                                  : zeroUV;
        const TexCoord &vt2 = (hasTexCoords && it2.vt < texCoords.size())
                                  ? texCoords[it2.vt]
                                  : zeroUV;

        fillTriangle(v0, v1, v2, 0, tile, fragment, vt0, vt1, vt2, tex);
    }
}


void Renderer::fillTriangle(const IntVertex2d &v0, const IntVertex2d &v1,
                            const IntVertex2d &v2, uint32_t color,
                            const Tile &tile, const Fragment &fg,
                            const TexCoord &vt0, const TexCoord &vt1, const
                            TexCoord &vt2, const Texture &tex) {
    IntVertex2d tempv0 = v0;
    IntVertex2d tempv1 = v1;
    IntVertex2d tempv2 = v2;

    tempv0.vt = vt0;
    tempv1.vt = vt1;
    tempv2.vt = vt2;

    sortVerticesAcsByY(tempv0, tempv1, tempv2);

    if (tempv0.y == tempv1.y) {
        fillTopTriangle(tempv0, tempv1, tempv2, tile, fg, tex);
    } else if (tempv1.y == tempv2.y) {
        fillBottomTriangle(tempv0, tempv1, tempv2, tile, fg, tex);
    } else {
        float t = static_cast<float>(tempv1.y - tempv0.y) / static_cast<float>(
                      tempv2.y - tempv0.y);
        int newX = std::lerp(tempv0.x, tempv2.x, t);
        float newZ = std::lerp(tempv0.z, tempv2.z, t);
        mml::vec3 newN = tempv0.n + (tempv2.n - tempv0.n) * t;
        mml::vec3 newP = tempv0.pos + (tempv2.pos - tempv0.pos) * t;
        TexCoord newVtDivW = tempv0.vt * tempv0.w + (
                                 tempv2.vt * tempv2.w - tempv0.vt * tempv0.w) *
                             t;
        float newInvW = std::lerp(tempv0.w, tempv2.w, t);
        TexCoord newVt = newVtDivW / newInvW;

        IntVertex2d tempv3 = {newX, tempv1.y, newZ, newN, newP, newVt, newInvW};
        fillBottomTriangle(tempv0, tempv1, tempv3, tile, fg, tex);
        fillTopTriangle(tempv1, tempv3, tempv2, tile, fg, tex);
    }
}

void Renderer::fillTopTriangle(const IntVertex2d &v0,
                               const IntVertex2d &v1,
                               const IntVertex2d &v2,
                               const Tile &tile,
                               const Fragment &fg, const Texture &tex) {
    int startY = v2.y;
    int endY = v0.y - 1;
    int dir = -1;

    Edge left{v2, v0};
    Edge right{v2, v1};

    fillFullTriangle(left, right, startY, endY, tile, dir, fg,
                     tex);
}

void Renderer::fillBottomTriangle(const IntVertex2d &v0,
                                  const IntVertex2d &v1,
                                  const IntVertex2d &v2,
                                  const Tile &tile,
                                  const Fragment &fg, const Texture &tex) {
    int startY = v0.y;
    int endY = v2.y;
    int dir = 1;

    Edge left{v0, v2};
    Edge right{v0, v1};

    fillFullTriangle(left, right, startY, endY, tile, dir, fg,
                     tex);
}


void Renderer::fillFullTriangle(Edge left, Edge right,
                                int startY,
                                int endY,
                                const Tile &tile, int dir,
                                const Fragment &fg, const Texture &tex) {
    for (int y = startY; y != endY; y += dir) {
        int x1 = static_cast<int>(left.start.x);
        int x2 = static_cast<int>(right.start.x);

        int cx1 = x1, cx2 = x2;
        if (!fastClipping(cx1, y, cx2, y,
                          tile.x, tile.y,
                          tile.x + tile.width,
                          tile.y + tile.height)) {
            left.interpolate(dir);
            right.interpolate(dir);
            continue;
        }

        float dx = static_cast<float>(x2 - x1);
        float zStep = (right.start.z - left.start.z) / dx;
        auto nStep = (right.start.n - left.start.n) / dx;
        auto posStep = (right.start.pos - left.start.pos) / dx;
        float invZStep = (right.start.invZ - left.start.invZ) / dx;
        auto vtDivZStep = (right.start.vtDivZ - left.start.vtDivZ) / dx;

        float offset = static_cast<float>(cx1 - x1);
        float zCurrent = left.start.z + zStep * offset;
        auto nCurrent = left.start.n + nStep * offset;
        auto posCurrent = left.start.pos + posStep * offset;
        auto vtDivZCurrent = left.start.vtDivZ + vtDivZStep * offset;
        auto invZCurrent = left.start.invZ + invZStep * offset;

        int rowOffset = y * width_;

        for (int x = cx1; x <= cx2; x++) {
            int idx = rowOffset + x;
            if (zCurrent < zBuffer->data[idx]) {
                zBuffer->data[idx] = zCurrent;
                auto vtCurrent = vtDivZCurrent / invZCurrent;
                //uint32_t color = tex.sample(vtCurrent.x, vtCurrent.y);
                uint32_t color = 0x00ff00;
                float shadow = sampleShadow(posCurrent);
                pixels[idx] = mode ? useLambert(fg, posCurrent, nCurrent, color, shadow)
                                   : usePhong(fg, posCurrent, nCurrent, color, shadow);
            }

            zCurrent += zStep;
            nCurrent += nStep;
            posCurrent += posStep;
            vtDivZCurrent += vtDivZStep;
            invZCurrent += invZStep;
        }

        left.interpolate(dir);
        right.interpolate(dir);
    }
}


uint32_t Renderer::usePhong(const Fragment &fg, const mml::vec3 &v,
                            const mml::vec3 &n, const uint32_t color, float shadow) {
    constexpr float ambient = 0.1f;
    const mml::vec3 N = mml::fastNormalize(n);

    const auto lightDir = mml::fastNormalize(fg.lightPos - v);
    const float NdotL = mml::dot(N, lightDir);
    const float diff = std::max(0.0f, NdotL);

    const mml::vec3 R = mml::fastNormalize(2.0f * NdotL * N - lightDir);
    const auto viewDir = mml::fastNormalize(fg.viewPos - v);

    float s = std::max(0.0f, mml::dot(R, viewDir));
    s *= s; s *= s; s *= s; s *= s; s *= s; s *= s; s *= s;

    const float intensity = ambient + (diff + s) * shadow;

    const auto r = static_cast<uint8_t>(
        std::min(
            255.0f, static_cast<float>((color >> 16) & 0xFF) * intensity));
    const auto g = static_cast<uint8_t>(
        std::min(
            255.0f, static_cast<float>((color >> 8) & 0xFF) * intensity));
    const auto b = static_cast<uint8_t>(
        std::min(255.0f, static_cast<float>(color & 0xFF) * intensity));

    return r << 16 | g << 8 | b;
}

uint32_t Renderer::useLambert(const Fragment &fg, const mml::vec3 &v,
                              const mml::vec3 &n, const uint32_t color, float shadow) {
    constexpr float ambient = 0.1f;
    const mml::vec3 lightDir = mml::fastNormalize(fg.lightPos - v);

    const float diff = std::max(0.0f, mml::dot(fg.n, lightDir));
    const float intensity = ambient + diff * shadow;

    const auto r = static_cast<uint8_t>(
        std::min(255.0f, static_cast<float>((color >> 16) & 0xFF) * intensity));
    const auto g = static_cast<uint8_t>(
        std::min(255.0f, static_cast<float>((color >> 8) & 0xFF) * intensity));
    const auto b = static_cast<uint8_t>(
        std::min(255.0f, static_cast<float>(color & 0xFF) * intensity));

    return r << 16 | g << 8 | b;
}

void Renderer::sortVerticesAcsByY(IntVertex2d &v0, IntVertex2d &v1,
                                  IntVertex2d &v2) {
    if (v0.y > v1.y) std::swap(v0, v1);
    if (v0.y > v2.y) std::swap(v0, v2);
    if (v1.y > v2.y) std::swap(v1, v2);
}

void Renderer::createZBuffer() {
    if (zBuffer) {
        zBuffer.reset();
    }
    zBuffer = std::make_unique<ZBuffer>(width_, height_);
    clearZBuffer();
}

void Renderer::clearZBuffer() const {
    std::fill_n(zBuffer->data, width_ * height_,
                1e30f);
}

void Renderer::beginShadowPass() {
    if (!shadowMap_)
        shadowMap_ = std::make_unique<float[]>(SHADOW_MAP_SIZE * SHADOW_MAP_SIZE);
    clearShadowMap();

    mml::vec3 lightTarget = lightPos * 2.0f;
    mml::mat4 lightView = mml::lookAt(lightPos, lightTarget, {0.0f, 1.0f, 0.0f});
    mml::mat4 lightProj = mml::projection(mml::radians(90.0f), 1.0f, 0.5f, 500.0f);
    shadowLightVP_ = lightProj * lightView;
}

void Renderer::clearShadowMap() {
    std::fill_n(shadowMap_.get(), SHADOW_MAP_SIZE * SHADOW_MAP_SIZE, 1e30f);
}

void Renderer::drawObjectShadow(const GameObject &obj) {
    const mml::mat4 model = obj.getModelMat();
    shadowLightMVP_ = shadowLightVP_ * model;

    const auto &indices = obj.getModel().getIndices();
    const auto &vertices = obj.getModel().getVertices();

    std::vector<ShadowVert> sverts(vertices.size());
    for (size_t i = 0; i < vertices.size(); i++)
        sverts[i] = transformVertexLight(vertices[i]);

    for (size_t i = 0; i < indices.size(); i += 3) {
        const auto &sv0 = sverts[indices[i].v];
        const auto &sv1 = sverts[indices[i + 1].v];
        const auto &sv2 = sverts[indices[i + 2].v];

        if (sv0.z < 0.0f || sv0.z > 1.0f ||
            sv1.z < 0.0f || sv1.z > 1.0f ||
            sv2.z < 0.0f || sv2.z > 1.0f) continue;

        fillShadowTriangle(sv0, sv1, sv2);
    }
}

Renderer::ShadowVert Renderer::transformVertexLight(const Vertex &v) const {
    mml::vec4 clip = shadowLightMVP_ * mml::vec4(v.pos, 1.0f);
    if (clip.w <= 0.0f) return {-1, -1, 2.0f};
    float invW = 1.0f / clip.w;
    constexpr float half = SHADOW_MAP_SIZE * 0.5f;
    return {
        static_cast<int>(clip.x * invW * half + half),
        static_cast<int>(-clip.y * invW * half + half),
        clip.z * invW
    };
}

void Renderer::fillShadowTriangle(ShadowVert v0, ShadowVert v1, ShadowVert v2) {
    if (v0.y > v1.y) std::swap(v0, v1);
    if (v0.y > v2.y) std::swap(v0, v2);
    if (v1.y > v2.y) std::swap(v1, v2);
    if (v0.y == v2.y) return;

    float totalDy = static_cast<float>(v2.y - v0.y);

    auto fillSpan = [this](int y, float xA, float xB, float zA, float zB) {
        if (y < 0 || y >= SHADOW_MAP_SIZE) return;
        if (xA > xB) { std::swap(xA, xB); std::swap(zA, zB); }
        int x0 = std::max(0, static_cast<int>(xA));
        int x1 = std::min(SHADOW_MAP_SIZE - 1, static_cast<int>(xB));
        if (x0 > x1) return;
        float dx = xB - xA;
        float zStep = (dx > 1e-6f) ? (zB - zA) / dx : 0.0f;
        float z = zA + zStep * (static_cast<float>(x0) - xA);
        int rowOff = y * SHADOW_MAP_SIZE;
        for (int x = x0; x <= x1; x++, z += zStep)
            if (z < shadowMap_[rowOff + x])
                shadowMap_[rowOff + x] = z;
    };

    if (v1.y > v0.y) {
        float lowerDy = static_cast<float>(v1.y - v0.y);
        for (int y = v0.y; y <= v1.y; y++) {
            float tL = static_cast<float>(y - v0.y) / lowerDy;
            float tR = static_cast<float>(y - v0.y) / totalDy;
            fillSpan(y,
                v0.x + (v1.x - v0.x) * tL, v0.x + (v2.x - v0.x) * tR,
                v0.z + (v1.z - v0.z) * tL, v0.z + (v2.z - v0.z) * tR);
        }
    }

    if (v2.y > v1.y) {
        float upperDy = static_cast<float>(v2.y - v1.y);
        for (int y = v1.y + 1; y <= v2.y; y++) {
            float tL = static_cast<float>(y - v1.y) / upperDy;
            float tR = static_cast<float>(y - v0.y) / totalDy;
            fillSpan(y,
                v1.x + (v2.x - v1.x) * tL, v0.x + (v2.x - v0.x) * tR,
                v1.z + (v2.z - v1.z) * tL, v0.z + (v2.z - v0.z) * tR);
        }
    }
}

float Renderer::sampleShadow(const mml::vec3 &worldPos) const {
    if (!shadowMap_) return 1.0f;

    mml::vec4 clip = shadowLightVP_ * mml::vec4(worldPos, 1.0f);
    if (clip.w <= 0.0f) return 1.0f;

    float invW = 1.0f / clip.w;
    float ndcZ = clip.z * invW;
    if (ndcZ < 0.0f || ndcZ > 1.0f) return 1.0f;

    constexpr float half = SHADOW_MAP_SIZE * 0.5f;
    int sx = static_cast<int>(clip.x * invW * half + half);
    int sy = static_cast<int>(-clip.y * invW * half + half);
    if (sx < 0 || sx >= SHADOW_MAP_SIZE || sy < 0 || sy >= SHADOW_MAP_SIZE) return 1.0f;

    constexpr float bias = 0.0005f;
    float shadow = 0.0f;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int px = std::clamp(sx + dx, 0, SHADOW_MAP_SIZE - 1);
            int py = std::clamp(sy + dy, 0, SHADOW_MAP_SIZE - 1);
            shadow += (ndcZ > shadowMap_[py * SHADOW_MAP_SIZE + px] + bias) ? 0.0f : 1.0f;
        }
    }
    return shadow / 9.0f;
}

void Renderer::drawText(std::string_view s, int x, int y) {
    for (const auto &ch: s) {
        // drawLetter(ch, );
    }
}

inline void Renderer::computeTriangleAABB(const IntVertex2d &v0,
                                          const IntVertex2d &v1,
                                          const IntVertex2d &v2,
                                          AABB &aabb) {
    int minX = v0.x;
    if (v1.x < minX) minX = v1.x;
    if (v2.x < minX) minX = v2.x;

    int minY = v0.y;
    if (v1.y < minY) minY = v1.y;
    if (v2.y < minY) minY = v2.y;

    int maxX = v0.x;
    if (v1.x > maxX) maxX = v1.x;
    if (v2.x > maxX) maxX = v2.x;

    int maxY = v0.y;
    if (v1.y > maxY) maxY = v1.y;
    if (v2.y > maxY) maxY = v2.y;

    aabb.minX = minX;
    aabb.minY = minY;
    aabb.maxX = maxX;
    aabb.maxY = maxY;
}

inline bool Renderer::testAABBTile(const AABB &bbox, const Tile &tile) {
    if (bbox.maxX < tile.x || bbox.minX > tile.x + tile.width) return false;
    if (bbox.maxY < tile.y || bbox.minY > tile.y + tile.height) return false;

    return true;
}
