#pragma once
#ifndef OPENGL_RESOURCES_MESH_INTERFACE_HPP_
#define OPENGL_RESOURCES_MESH_INTERFACE_HPP_

#include <stdint.h>

namespace OpenGL::Resources
{
    class IMesh
    {
    public:
        virtual void Bind()               = 0;
        virtual void Unbind()             = 0;
        virtual uint32_t GetVertexCount() = 0;
        virtual uint32_t GetIndexCount()  = 0;
    };
}

#endif // OPENGL_RESOURCES_MESH_INTERFACE_HPP_
