#pragma once
#ifndef OPENGL_BUFFERS_INDEX_BUFFER_HPP_
#define OPENGL_BUFFERS_INDEX_BUFFER_HPP_

#include <stdint.h>
#include <vector>

namespace OpenGL::Buffers
{
    class IndexBuffer
    {
    public:
        IndexBuffer(unsigned int* data, size_t elements);
        IndexBuffer(std::vector<uint32_t>& data) : IndexBuffer(data.data(), data.size()) { }
        ~IndexBuffer();

        IndexBuffer(const IndexBuffer& other)             = delete;
        IndexBuffer(IndexBuffer&& other)                  = delete;
        IndexBuffer& operator=(const IndexBuffer& other)  = delete;
        IndexBuffer& operator=(const IndexBuffer&& other) = delete;

        void Bind();
        void Unbind();
        uint32_t GetId();

    private:
        uint32_t m_bufferId = 0;
    };
}

#endif // OPENGL_BUFFERS_INDEX_BUFFER_HPP_
