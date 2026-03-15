// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java: https://pvs-studio.com

//
// Created by divmone on 1/29/2026.
//

#ifndef LAB1_RENDERER_H
#define LAB1_RENDERER_H

#include <windows.h>
#include <vector>
#include "mml.h"
#include "Utils.h"
#include "Model.h"
#include "GameObject.h"
#include "Camera.h"
#include "RenderAPI.h"
#include "TaskSystem.h"

constexpr static int TILES_X = 6;
constexpr static int TILES_Y = 6;

class Renderer {
public:
    Renderer(HWND hwnd, int width, int height, std::shared_ptr<Camera> camera);

    ~Renderer();

    void beginShadowPass();
    void drawObjectShadow(const GameObject &obj);

    void beginRender();

    void endRender();

    void drawObject(const GameObject &obj);

    void updateViewPort(int width, int height);

    void setCamera(const std::shared_ptr<Camera> &cam);
    int getMode(){return mode;}
    void setMode(int mode_) {
        ts.wait();
        mode = mode_;
    }
private:
    int mode = 0;

    HWND hwnd_;
    HDC hdc_;
    int width_;
    int height_;
    BITMAPINFO bitmapinfo_;
    HDC memHdc_ = nullptr;
    HBITMAP hBitmap_ = nullptr;
    HBITMAP hOldBitmap_ = nullptr;

    uint32_t *pixels;

    void init();

    IntVertex2d transformVertex(const Vertex &v, const mml::mat4 &model);

    mml::mat4 projection{1.0f};
    mml::mat4 viewPort{1.0f};
    mml::mat4 mvp{1.0f};
    mml::mat4 vp{1.0f};

    std::vector<Vertex> vertices_;
    std::vector<uint32_t> indices_;

    // Pre-allocated per-frame buffers (avoid heap alloc every drawObject call)
    std::vector<IntVertex2d> transformedVerts_;
    std::vector<std::vector<uint32_t>> tileIndices_;

    void initMatrices();

    void clearColor(uint32_t color);

    std::shared_ptr<Camera> camera;
    TaskSystem ts;

    void createTiles();


    std::array<Tile, TILES_X * TILES_Y> tiles;


    static void computeTriangleAABB(const IntVertex2d &v0,
                                    const IntVertex2d &v1,
                                    const IntVertex2d &v2, AABB &aabb);

    static bool testAABBTile(const AABB &bbox, const Tile &tile);

    bool fastClipping(int &x0, int &y0, int &x1, int &y1,
                      int xMin, int yMin, int xMax, int yMax);

    void drawTile(const std::vector<Index> &indices,
                  const std::vector<IntVertex2d> &transformedVerts,
                  const Tile &tile, uint32_t color, const std::vector<uint32_t> &tileIndices, const
                  std::vector<TexCoord> &texCoords, const Texture&);

    void fillTriangle(const IntVertex2d &v0, const IntVertex2d &v1,
                      const IntVertex2d &v2, uint32_t color,
                      const Tile &tile, const Fragment &fg, const TexCoord &vt0, const TexCoord &vt1, const
                      TexCoord &vt2, const Texture &tex);

    void fillTopTriangle(const IntVertex2d &v0, const IntVertex2d &v1,
                         const IntVertex2d &v2,
                         const Tile &tile, const Fragment &fg, const Texture &tex);

    void fillBottomTriangle(const IntVertex2d &v0, const IntVertex2d &v1,
                            const IntVertex2d &v2,
                            const Tile &tile, const Fragment &fg, const Texture &tex);

    void fillFullTriangle(Edge left, Edge right,
                          int startY,
                          int endY,
                          const Tile &tile, int dir,
                          const Fragment &fg, const Texture &tex);

    uint32_t useLambert(const Fragment &fg, const mml::vec3 &v,
                               const mml::vec3 &n, uint32_t color, float shadow);

    static uint32_t usePhong(const Fragment &fg, const mml::vec3 &v,
                             const mml::vec3 &n, uint32_t color, float shadow);

    static constexpr int SHADOW_MAP_SIZE = 1024;
    std::unique_ptr<float[]> shadowMap_;
    mml::mat4 shadowLightVP_;
    mml::mat4 shadowLightMVP_;

    void clearShadowMap();
    float sampleShadow(const mml::vec3 &worldPos) const;

    struct ShadowVert { int x, y; float z; };
    ShadowVert transformVertexLight(const Vertex &v) const;
    void fillShadowTriangle(ShadowVert v0, ShadowVert v1, ShadowVert v2);

    void sortVerticesAcsByY(IntVertex2d &v0, IntVertex2d &v1, IntVertex2d &v2);

    std::unique_ptr<ZBuffer> zBuffer;

    void createZBuffer();

    void clearZBuffer() const;

    mml::vec3 lightPos{100, 100, 0};

    void drawText(std::string_view s, int x, int y);
};

#endif //LAB1_RENDERER_H