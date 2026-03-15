//
// Created by divmone on 2/3/2026.
//

#ifndef LAB1_GAMEOBJECT_H
#define LAB1_GAMEOBJECT_H

#include <memory>
#include "Model.h"
#include "mml.h"
#include "Texture.h"

enum class TextureType {
    Diffuse,
    Normal,
    Specular
};

class GameObject {
public:
    GameObject() = default;
    GameObject(std::shared_ptr<Model> model): model_(model){}

    void setPosition(const mml::vec3 pos){
        position_ = pos;
        updateMat();
    }

    void setRotation(const mml::vec3 rot){
        rotation_ = rot;
        updateMat();
    }
    void setScale(const mml::vec3 scale){
        scale_ = scale;
        updateMat();
    }

    const mml::mat4 &getModelMat() const{
        return modelMat_;
    }

    const Model& getModel() const{
        return *model_;
    }

    const mml::vec3 &getPosition() const {
        return position_;
    }

    const mml::vec3 &getRotation() const {
        return rotation_;
    }

    const mml::vec3 &getScale() const {
        return scale_;
    }

    bool getCached() const {
        return isCached_;
    }

    void setCached(bool value){
        isCached_ = value;
    }

    void addTexture(TextureType type, std::unique_ptr<Texture> tex) {
        textures_[static_cast<int>(type)] = std::move(tex);
    }

    const Texture& getTexture(TextureType type) const {
        return *textures_[static_cast<int>(type)];
    }

private:
    void updateMat(){
        modelMat_ = mml::translate(position_) *
                    mml::rotationY(rotation_.y) *
                    mml::rotationX(rotation_.x) *
                    mml::rotationZ(rotation_.z) *
                    mml::scale(scale_);
    }

    std::shared_ptr<Model> model_;

    std::array<std::unique_ptr<Texture>, 3> textures_;

    mml::mat4 modelMat_{1.0f};
    mml::vec3 position_{0.0f};
    mml::vec3 rotation_{0.0f};
    mml::vec3 scale_{1.0f};

    bool isCached_ = false;
};


#endif //LAB1_GAMEOBJECT_H
