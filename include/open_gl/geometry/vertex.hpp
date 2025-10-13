#pragma once
#ifndef OPENGL_GEOMETRY_VERTEX_HPP_
#define OPENGL_GEOMETRY_VERTEX_HPP_

#include <array>

namespace OpenGL::Geometry
{
    struct Vertex
    {
        std::array<float, 3> Position;
        std::array<float, 2> TexCoords;
        std::array<float, 3> Normals;
        std::array<float, 3> Tangent;
        std::array<float, 3> Bitangent;
    };
}

#endif // OPENGL_GEOMETRY_VERTEX_HPP_
