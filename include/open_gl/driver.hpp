#pragma once
#ifndef OPENGL_DRIVER_HPP_
#define OPENGL_DRIVER_HPP_

#include <stdint.h>

#ifndef WIN32
#define __stdcall
#endif

namespace OpenGL
{
    class Driver
    {
    public:
        Driver(bool debug = false);
        ~Driver() = default;

        Driver(const Driver& other)             = delete;
        Driver(Driver&& other)                  = delete;
        Driver& operator=(const Driver& other)  = delete;
        Driver& operator=(const Driver&& other) = delete;

    private:
        static void __stdcall GLDebugMessageCallback(uint32_t source, uint32_t type,
            uint32_t id, uint32_t severity, int32_t length,
            const char* message, const void* userParam);
        void initGlew();

    };
}

#endif // OPENGL_DRIVER_HPP_
