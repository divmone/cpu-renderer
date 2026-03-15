//
// Created by divmone on 2/2/2026.
//

#ifndef LAB1_MODEL_H
#define LAB1_MODEL_H

#include <vector>
#include <cstdint>
#include "RenderAPI.h"


class Model {
public:
    Model(const std::vector<Vertex> &v, const std::vector<Index> &i, const std::vector<TexCoord> &t);

    const std::vector<Vertex> &getVertices() const;

    const std::vector<Index> &getIndices() const;
    const mml::mat4 &getModelMat() const;
    const std::vector<Vertex> &getNormals() const;
    const std::vector<TexCoord> &getTexCoords() const;

private:
    std::vector<Vertex> vertices_;
    std::vector<Index> indices_;
    std::vector<Vertex> normals_;
    std::vector<TexCoord> texCoords_;

    void calculateNormals();

    mml::mat4 modelMat_{1.0f};

};


#endif //LAB1_MODEL_H
