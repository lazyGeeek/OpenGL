#pragma once
#ifndef OPENGL_RESOURCES_MODEL_HPP_
#define OPENGL_RESOURCES_MODEL_HPP_

#include <filesystem>
#include <list>
#include <memory>
#include <string>

namespace OpenGL::Resources
{
    class Mesh;

    class Model
    {
    public:
        ~Model();

        Model(const Model& other)             = delete;
        Model(Model&& other)                  = delete;
        Model& operator=(const Model& other)  = delete;
        Model& operator=(const Model&& other) = delete;

        const std::list<std::shared_ptr<Mesh>>& GetMeshes() const;

        void SetMeshes(const std::list<std::shared_ptr<Mesh>>& meshes);

        static std::unique_ptr<Model> CreatePtr();

    private:
        Model() = default;

        std::list<std::shared_ptr<Mesh>> m_meshes;
    };
}

#endif // OPENGL_RESOURCES_MODEL_HPP_
