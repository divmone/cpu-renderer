//
// Created by divmone on 2/2/2026.
//

#include "Model.h"

Model::Model(const std::vector<Vertex> &v, const std::vector<Index> &i, const std::vector<TexCoord> &t) : vertices_(v), indices_(i), texCoords_(t) {
    calculateNormals();
}

const std::vector<Vertex> &Model::getVertices() const {
    return vertices_;
}

const std::vector<Index> &Model::getIndices() const {
    return indices_;
}

const mml::mat4 &Model::getModelMat() const {
    return modelMat_;
}

const std::vector<Vertex> & Model::getNormals() const {
    return normals_;
}

const std::vector<TexCoord> & Model::getTexCoords() const {
    return texCoords_;
}

void Model::calculateNormals() {


    for (size_t i = 0; i < indices_.size(); i += 3) {
        auto it0 = indices_[i].v;
        auto it1 = indices_[i + 1].v;
        auto it2 = indices_[i + 2].v;

        const auto &v0 = vertices_[it0];
        const auto &v1 = vertices_[it1];
        const auto &v2 = vertices_[it2];

        mml::vec3 t1 = v1.pos - v0.pos;
        mml::vec3 t2 = v2.pos - v0.pos;
        const auto n = mml::cross(t1, t2);

        vertices_[it0].normal += n;
        vertices_[it1].normal += n;
        vertices_[it2].normal += n;
    }

    for (auto& n: vertices_) {
        n.normal = mml::normalize(n.normal);
    }
}
