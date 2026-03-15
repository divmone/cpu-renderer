//
// Created by divmone on 2/3/2026.
//

#ifndef LAB1_CAMERA_H
#define LAB1_CAMERA_H

#include "mml.h"

enum class CameraDirections{
    Up, Down, Right, Left, Forward, Backward
};
class Camera {
public:
    Camera() = default;

    Camera(const mml::vec3 &pos, const mml::vec3 &worldUp = {0.0, 1.0, 0.0}, float yaw = 0.0f, float pitch = 0.0f):
            position(pos), worldUp(worldUp), yaw(yaw), pitch(pitch) {
        updateVectors();
        updateMatrix();
    }

    const mml::mat4 &getLookAt();
    void setYaw(float yaw);
    void setPitch(float pitch);
    void setPosition(const mml::vec3 &pos);

    void move(CameraDirections direction, float deltaTime);
    void rotate(int deltaX, int deltaY);

    void update(float deltaTime);

    const mml::vec3& getPosition() const;
private:
    void updateMatrix();
    void updateVectors();

    mml::vec3 position{0.0};
    mml::vec3 front{0.0, 0.0, 0.0};
    mml::vec3 up{0.0};
    mml::vec3 right{0.0};
    mml::vec3 worldUp{0.0, 1.0, 0.0};
    float yaw = -90.0f, pitch = 0.0f;
    mml::mat4 view{1.0};
    float speed = 10.0f;
    const float sensitivity = 0.1f;

    mml::vec3 velocity{0.0};
};


#endif //LAB1_CAMERA_H
