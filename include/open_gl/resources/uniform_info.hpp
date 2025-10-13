#pragma once
#ifndef OPENGL_RESOURCES_UNIFORM_INFO_HPP_
#define OPENGL_RESOURCES_UNIFORM_INFO_HPP_

#include <string>
#include <any>

#include "open_gl/resources/uniform_type.hpp"

namespace OpenGL::Resources
{
    struct UniformInfo
    {
        UniformType Type;
        std::string Name;
        uint32_t    Location;
        std::any    DefaultValue;
    };
}

#endif // OPENGL_RESOURCES_UNIFORM_INFO_HPP_
