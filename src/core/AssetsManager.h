//
// Created by divmone on 2/2/2026.
//

#ifndef LAB1_ASSETSMANAGER_H
#define LAB1_ASSETSMANAGER_H

#include <string>
#include <memory>

#include "GameObject.h"
#include "Model.h"
#include "Texture.h"
#include "utils/json.hpp"

struct SceneData {
    struct ObjectData {
        std::string name;
        std::string modelPath;
        std::string diffusePath;
        std::string normalPath;
        mml::vec3   position;
    };
    std::vector<ObjectData> objects;
};

class AssetsManager {
public:
    static SceneData load(const std::string& path);
    static std::shared_ptr<Model> loadOBJ(const std::string &pathToFile);

    static std::unique_ptr<Texture> loadTexture(const std::string &pathToFile);
};


#endif //LAB1_ASSETSMANAGER_H
