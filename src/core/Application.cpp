//
// Created by divmone on 1/29/2026.
//

#include "Application.h"

#include "Events/KeyEvent.h"
#include "Events/WindowResizeEvent.h"
#include "Events/KeyDownEvent.h"
#include "AssetsManager.h"
#include "Events/MouseMoveEvent.h"
#include <ranges>

Application::Application(HINSTANCE hinstance) : hInstance_(hinstance) {
}

void Application::init() {
    window_ = std::make_shared<Window>(hInstance_, 1920, 1080);
    window_->setEventCallback([this](Event &e) { this->onEvent(e); });
    camera_ = std::make_shared<Camera>(mml::vec3{5.0, 1.0, 0.0});
    renderer_ = std::make_shared<Renderer>(window_->getHwnd(),
                                           window_->getWidth(),
                                           window_->getHeight(), camera_);


    loadFromJSON("../../configs/scene.json");

    // createObject("box",
    //     "../../assets/box_example/box.obj",
    //     "../../assets/box_example/textures/box_example_None_BaseColor.png",
    //     "../../assets/box_example/textures/box_example_None_Normal.png");
    //
    // objects["box"]->setPosition({0.0, 0.0, 0.0});
    //
    // createObject("box2",
    //   "../../assets/box_example/box.obj",
    //   "../../assets/box_example/textures/box_example_None_BaseColor.png",
    //   "../../assets/box_example/textures/box_example_None_Normal.png");
    //
    // objects["box2"]->setPosition({5.0, 0.0, 0.0});
    // // objects.emplace(
    // //     "box", AssetsManager::loadOBJ("../../assets/box_example/box.obj"));

    renderer_->setCamera(camera_);
}

void Application::run() {
    init();

    lastTime_ = std::chrono::high_resolution_clock::now();
    while (isRunning_) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<float> delta = currentTime - lastTime_;
        deltaTime_ = delta.count();
        lastTime_ = currentTime;

        window_->processMessage();

        if (keysPressed_[static_cast<int>(KeyCode::K_W)])
            camera_->move(CameraDirections::Forward, deltaTime_);
        if (keysPressed_[static_cast<int>(KeyCode::K_S)])
            camera_->move(CameraDirections::Backward, deltaTime_);
        if (keysPressed_[static_cast<int>(KeyCode::K_A)])
            camera_->move(CameraDirections::Left, deltaTime_);
        if (keysPressed_[static_cast<int>(KeyCode::K_D)])
            camera_->move(CameraDirections::Right, deltaTime_);
        if (keysPressed_[static_cast<int>(KeyCode::K_Q)])
            camera_->move(CameraDirections::Down, deltaTime_);
        if (keysPressed_[static_cast<int>(KeyCode::K_E)])
            camera_->move(CameraDirections::Up, deltaTime_);
        if (keysPressed_[static_cast<int>(KeyCode::K_Escape)])
            isRunning_ = false;

        camera_->update(deltaTime_);

        renderer_->beginShadowPass();
        for (auto &[name, val]: objects) {
            renderer_->drawObjectShadow(*val);
        }

        renderer_->beginRender();
        for (auto &[name, val]: objects) {
            renderer_->drawObject(*val);
        }

        renderer_->endRender();

        //angle += 0.01;
        if (angle > 360) {
            angle = 0;
        }
    }

    cleanup();
}

void Application::cleanup() {
}

void Application::onEvent(Event &event) {
    switch (event.getEventType()) {
        case EventType::WindowClose:
            onWindowClose(event);
            break;
        case EventType::WindowResize:
            onWindowResize(event);
            break;
        case EventType::KeyDown:
            onKeyDown(event);
            break;
        case EventType::KeyUp:
            onKeyUp(event);
            break;
        case EventType::MouseMove:
            onMouseMove(event);
            break;
        default:
            break;
    }
}


void Application::onWindowResize(Event &event) {
    if (renderer_) {
        WindowResizeEvent &resizeEvent = static_cast<WindowResizeEvent &>(
            event);
        renderer_->updateViewPort(resizeEvent.width_, resizeEvent.height_);
    }
}

void Application::onKeyDown(Event &event) {
    KeyDownEvent &keyEvent = static_cast<KeyDownEvent &>(event);
    keysPressed_[static_cast<int>(keyEvent.getKeyCode())] = true;

    if (keyEvent.getKeyCode() == KeyCode::K_M) {
        renderer_->setMode(renderer_->getMode() ? 0 : 1);
    }
    //
    //
    //    KeyDownEvent& keyEvent = static_cast<KeyDownEvent&>(event);
    //
    //    const float moveSpeed = 10.0f;
    //    const float rotateSpeed = 0.1f;
    //
    //    switch (keyEvent.getKeyCode()) {
    //        case KeyCode::K_Escape:
    //            onWindowClose(event);
    //            break;
    //
    //        case KeyCode::K_W: {
    //            camera_->move(CameraDirections::Forward, deltaTime_);
    //            break;
    //        }
    //        case KeyCode::K_S: {
    //            camera_->move(CameraDirections::Backward, deltaTime_);
    //            break;
    //        }
    //        case KeyCode::K_A: {
    //            camera_->move(CameraDirections::Left, deltaTime_);
    //            break;
    //        }
    //        case KeyCode::K_D: {
    //            camera_->move(CameraDirections::Right, deltaTime_);
    //            break;
    //        }
    //        case KeyCode::K_Q: {
    //            camera_->move(CameraDirections::Down, deltaTime_);
    //            break;
    //        }
    //        case KeyCode::K_E: {
    //            camera_->move(CameraDirections::Up, deltaTime_);
    //            break;
    //        }
    //
    //        default:
    //            break;
    //    }
}

void Application::onKeyUp(Event &event) {
    KeyUpEvent &keyEvent = static_cast<KeyUpEvent &>(event);
    keysPressed_[static_cast<int>(keyEvent.getKeyCode())] = false;
}

void Application::onWindowClose(Event &event) {
    isRunning_ = false;
    event.isHandled_ = true;
}

void Application::onMouseMove(Event &event) {
    auto &moveEvent = static_cast<MouseMoveEvent &>(event);
    camera_->rotate(moveEvent.getXY().first, moveEvent.getXY().second);
}

void Application::createObject(const std::string &name,
                               const std::string &pathToModel,
                               const std::string &pathToDifTex, const std::
                               string &pathToNormalMap) {
    std::unique_ptr<Texture> diffMap;
    if (!pathToDifTex.empty()) {
        diffMap = std::move(AssetsManager::loadTexture(pathToDifTex.data()));
    }

    std::unique_ptr<Texture> normalMap;
    if (!pathToNormalMap.empty()) {
        normalMap = std::move(AssetsManager::loadTexture(pathToNormalMap.data()));
    }

    std::shared_ptr<Model> model = AssetsManager::loadOBJ(pathToModel.data());
    GameObject obj(model);
    obj.addTexture(TextureType::Diffuse, std::move(diffMap));
    obj.addTexture(TextureType::Normal, std::move(normalMap));
    objects.emplace(name, std::make_unique<GameObject>(std::move(obj)));
}

void Application::loadFromJSON(const std::string &path) {
    SceneData scene = AssetsManager::load(path);
    for (const auto&[name, modelPath, diffusePath, normalPath, position]: scene.objects) {
        createObject(name, modelPath, diffusePath, normalPath);
        objects[name]->setPosition(position);
    }
}
