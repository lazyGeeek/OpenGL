#pragma once
#ifndef OPENGL_SETTINGS_RENDERING_CAPABILITY_HPP_
#define OPENGL_SETTINGS_RENDERING_CAPABILITY_HPP_

namespace OpenGL::Settings
{
    enum class ERenderingCapability
    {
        Blend                 = 0x0BE2,
        CullFace              = 0x0B44,
        DepthTest             = 0x0B71,
        Dither                = 0x0BD0,
        PolygonOffsetFill     = 0x8037,
        SampleAlphaToCoverage = 0x809E,
        SampleCoverage        = 0x80A0,
        ScissorTest           = 0x0C11,
        StencilTest           = 0x0B90,
        Multisample           = 0x809D 
    };
}

#endif // OPENGL_SETTINGS_RENDERING_CAPABILITY_HPP_
