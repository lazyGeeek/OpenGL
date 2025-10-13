#pragma once
#ifndef OPENGL_SETTINGS_RASTERIZATION_MODE_HPP_
#define OPENGL_SETTINGS_RASTERIZATION_MODE_HPP_

namespace OpenGL::Settings
{
    enum class ERasterizationMode
    {
        Point = 0x1B00,
        Line  = 0x1B01,
        Fill  = 0x1B02 
    };
}

#endif // OPENGL_SETTINGS_RASTERIZATION_MODE_HPP_
