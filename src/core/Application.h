//
// Created by divmone on 1/29/2026.
//

#ifndef LAB1_APPLICATION_H
#define LAB1_APPLICATION_H

#include <memory>
#include <chrono>
#include "Window.h"
#include "Renderer.h"
#include "Model.h"
#include "GameObject.h"
#include "Camera.h"

class Application {
public:
    Application(HINSTANCE hinstance);

    void init();
    void run();
    void cleanup();

private:
    HINSTANCE hInstance_;
    std::shared_ptr<Window> window_;
    std::shared_ptr<Renderer> renderer_;
    bool keysPressed_[256] = {false};
    void onEvent(Event &event);
    void onWindowResize(Event& event);
    void onKeyDown(Event& event);
    void onKeyUp(Event& event);
    void onWindowClose(Event& event);
    void onMouseMove(Event& event);

    bool isRunning_ = true;

    std::unordered_map<std::string, std::unique_ptr<GameObject>> objects;
    std::shared_ptr<Camera> camera_;

    std::chrono::time_point<std::chrono::high_resolution_clock> lastTime_;
    float deltaTime_ = 0.0f;
    float angle = 0.0f;

    void createObject(const std::string &name,
                      const std::string &pathToModel,
                      const std::string &pathToDifTex, const std::string &pathToNormalMap);

    void loadFromJSON(const std::string& path);
};


#endif //LAB1_APPLICATION_H
