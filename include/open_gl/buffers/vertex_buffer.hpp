#pragma once
#ifndef OPENGL_BUFFERS_VERTEX_BUFFER_HPP_
#define OPENGL_BUFFERS_VERTEX_BUFFER_HPP_

#include <stdint.h>
#include <vector>

namespace OpenGL::Buffers
{
    template<typename T>
    class VertexBuffer
    {
    public:
        VertexBuffer(T* data, size_t elements);
        VertexBuffer(std::vector<T>& data);

        ~VertexBuffer();

        void Bind();
        void Unbind();

        uint32_t GetId();

    private:
        uint32_t m_bufferId = 0;
    };
}

#include "open_gl/buffers/vertex_buffer.inl"

#endif // OPENGL_BUFFERS_VERTEX_BUFFER_HPP_
