#pragma once
#ifndef OPENGL_SETTINGS_CULL_FACE_HPP_
#define OPENGL_SETTINGS_CULL_FACE_HPP_

namespace OpenGL::Settings
{
    enum class ECullFace
    {
        Front        = 0x0404,
        Back         = 0x0405,
        FrontAndBack = 0x0408
    };
}

#endif // OPENGL_SETTINGS_CULL_FACE_HPP_
