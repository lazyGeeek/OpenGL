# OpenGL

[![CI](https://github.com/lazyGeeek/OpenGL/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/lazyGeeek/OpenGL/actions/workflows/ci.yml)

A C++17 shared library that wraps the parts of OpenGL a small renderer needs
in typed classes: GLEW loading and debug output, render state, buffers,
framebuffers, shaders, textures and meshes. Every `GL_*` enum it takes is a
scoped `enum class`.

It doesn't create a window or a context. The application makes an OpenGL
3.2+ core context current first, for example with the
[Window](https://github.com/lazyGeeek/Window) library.

---

## Table of Contents

- [Overview](#overview)
- [Requirements](#requirements)
- [Getting Started](#getting-started)
  - [1. Build Third-Party Dependencies](#1-build-third-party-dependencies)
  - [2. Add the Library to a Project](#2-add-the-library-to-a-project)
  - [3. Build It on Its Own](#3-build-it-on-its-own)
- [Usage](#usage)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Continuous Integration](#continuous-integration)
- [Dependencies](#dependencies)

---

## Overview

The application creates a context, then a `Driver` to load OpenGL through
GLEW. A `Renderer` sets render state and draws any `IMesh`; shaders,
textures and framebuffers are created through the resource and buffer
classes.

```mermaid
flowchart LR
    App["Application"] -->|"context current"| Ctx["OpenGL context (Window, SDL, ...)"]
    App -->|"once, after the context"| Driver["Driver"]
    App --> Renderer["Renderer"]
    App --> Resources["Shader, Texture, Material, Mesh, Model"]
    App --> Buffers["VertexBuffer, IndexBuffer, VertexArray, FrameBuffer"]
    Renderer -->|"Draw()"| Mesh["IMesh"]
    Driver --> GLEW["GLEW"]
    Renderer --> GL["OpenGL driver"]
    Resources --> GL
    Buffers --> GL
```

| Type | Header | Role |
| --- | --- | --- |
| `OpenGL::Driver` | `open_gl/driver.hpp` | Loads OpenGL with GLEW; turns on debug output; sets the default blend function and cull face. |
| `OpenGL::Renderer` | `open_gl/renderer.hpp` | Clear, viewport, capabilities, depth, stencil, culling, color mask, `glGet*` queries, `Draw()`. |
| `OpenGL::Buffers::VertexBuffer<T>` | `open_gl/buffers/vertex_buffer.hpp` | A `GL_ARRAY_BUFFER` filled once (`GL_STATIC_DRAW`). |
| `OpenGL::Buffers::IndexBuffer` | `open_gl/buffers/index_buffer.hpp` | A `GL_ELEMENT_ARRAY_BUFFER` of `uint32_t` indices. |
| `OpenGL::Buffers::VertexArray` | `open_gl/buffers/vertex_array.hpp` | A vertex array object; `BindAttribute()` describes one attribute of a vertex buffer. |
| `OpenGL::Buffers::FrameBuffer` | `open_gl/buffers/frame_buffer.hpp` | Offscreen target: an RGB color texture and a depth-stencil renderbuffer. |
| `OpenGL::Resources::Shader` | `open_gl/resources/shader.hpp` | Compiles and links vertex, fragment and optional geometry shaders from files; sets and reads uniforms. |
| `OpenGL::Resources::Texture` | `open_gl/resources/texture.hpp` | RGBA 2D textures from an image file (stb_image), from memory or from one color. |
| `OpenGL::Resources::IMesh` | `open_gl/resources/mesh_interface.hpp` | What `Renderer::Draw()` needs: bind, unbind, vertex and index counts. |
| `OpenGL::Resources::Mesh` | `open_gl/resources/mesh.hpp` | An `IMesh` built from `Geometry::Vertex` data and indices, with a `Material`. |
| `OpenGL::Resources::Material` | `open_gl/resources/material.hpp` | A diffuse texture bound to a shader's `diffuse` sampler. |
| `OpenGL::Resources::Model` | `open_gl/resources/model.hpp` | A list of meshes. |
| `OpenGL::Geometry::Vertex` | `open_gl/geometry/vertex.hpp` | Position, texture coordinates, normal, tangent, bitangent. |
| `OpenGL::Settings` enums | `open_gl/settings/` | Typed `GL_*` values: primitives, capabilities, comparisons, stencil operations, pixel formats, filters. |

Design and internals are described in [docs/Architecture.md](docs/Architecture.md).

---

## Requirements

| Tool | Version |
| --- | --- |
| **CMake** | 3.27 or newer for the CI project; the library itself is added with `add_subdirectory` |
| **C++ compiler** | GCC or Clang with C++17; CI also builds as C++23 |
| **Python** | 3.x, for the dependency script |
| **OpenGL development files** | Linux: `libgl-dev`, `libglu1-mesa-dev`, `libx11-dev` (to build GLEW) |
| **At run time** | A current OpenGL 3.2+ core context; 4.3+ or `KHR_debug` for debug output |

---

## Getting Started

### 1. Build Third-Party Dependencies

From the project root:

```sh
python3 thirdparty/build_dependencies.py   # Windows: python thirdparty\build_dependencies.py
```

The script uses the archives committed in `thirdparty/`, so it works offline.
It builds GLEW 2.2.0 as a shared library, unpacks glm and `stb_image.h`, and
stages them:

```
thirdparty/
├── include/    GL/ (GLEW), glm/, stb/stb_image.h
├── libs/       Import and static libraries (.lib, .a, .dylib)
└── bins/       Runtime libraries (.dll, .so, .pdb)
```

Each run deletes and rebuilds these three folders. The script exits with a
non-zero code when a step fails. These folders are not committed.

### 2. Add the Library to a Project

The library is meant to be a subdirectory of the program that uses it. Its
`CMakeLists.txt` has no `project()` of its own:

```cmake
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
add_subdirectory(external/OpenGL)

# The library keeps its include folders private: add them for its users.
target_include_directories(OpenGL SYSTEM PUBLIC
    "${CMAKE_SOURCE_DIR}/external/OpenGL/include"
    "${CMAKE_SOURCE_DIR}/external/OpenGL/thirdparty/include")
target_compile_definitions(OpenGL PUBLIC GLEW_NO_GLU)   # optional: skip GLU

target_link_libraries(MyApp PRIVATE OpenGL)
```

When it is configured, the library copies everything in `thirdparty/bins/`
and `thirdparty/libs/` to `CMAKE_RUNTIME_OUTPUT_DIRECTORY`, so set that
first. The copy happens at configure time and cannot use `$<CONFIG>`. The
Visualizer gives it a plain folder and copies GLEW next to each executable
after the build; see `Visualizer/cmake/ThirdParty.cmake`.

### 3. Build It on Its Own

The `ci/` project adds the library the same way, and builds a program that
includes every public header and links to the library:

```sh
python3 thirdparty/build_dependencies.py
cmake -S ci -B build -G Ninja -DCMAKE_CXX_STANDARD=23
cmake --build build
./build/bin/include_all
```

There are no unit tests; the library is exercised by the program that uses it.

---

## Usage

Link against the `OpenGL` target and include headers as `"open_gl/<path>.hpp"`.

### Starting Up

Create the `Driver` once, after the context is current and before any other
class of the library:

```cpp
#include "open_gl/driver.hpp"
#include "open_gl/renderer.hpp"

// The window and its context exist and are current.
OpenGL::Driver   driver { /* debug = */ true };
OpenGL::Renderer renderer;

renderer.SetClearColor(0.1f, 0.1f, 0.12f);
renderer.SetCapability(OpenGL::Settings::ERenderingCapability::DepthTest, true);
```

With `debug = true` and a debug context, OpenGL's messages are printed to
`std::cout`, colored by severity.

### Shaders

```cpp
#include "open_gl/resources/shader.hpp"

auto shader = OpenGL::Resources::Shader::CreateUniquePtr({
    .Name     = "lines",
    .Vertex   = "shaders/lines.vert",
    .Fragment = "shaders/lines.frag",
    // .Geometry = "shaders/lines.geom",
});

shader->Bind();
shader->SetUniformMat4("u_viewProjection", viewProjection);
```

A missing file, a compile error or a link error throws; the message holds
OpenGL's log. The designated initializers above need C++20; in C++17, fill
`ShaderInfo` field by field.

### Drawing Your Own Geometry

Implement `IMesh` over a vertex array and a vertex buffer, then draw it with
the `Renderer`:

```cpp
#include "open_gl/buffers/vertex_array.hpp"
#include "open_gl/buffers/vertex_buffer.hpp"
#include "open_gl/resources/mesh_interface.hpp"

class Lines final : public OpenGL::Resources::IMesh
{
public:
    explicit Lines(std::vector<float>& xyz)
        : m_buffer { xyz }, m_count { static_cast<uint32_t>(xyz.size() / 3) }
    {
        m_array.BindAttribute(0, m_buffer, OpenGL::Buffers::EType::Float,
                              3, 3 * sizeof(float), 0);
        m_array.Unbind();
    }

    void Bind() override { m_array.Bind(); }
    void Unbind() override { m_array.Unbind(); }
    uint32_t GetVertexCount() override { return m_count; }
    uint32_t GetIndexCount() override { return 0; }   // 0: glDrawArrays

private:
    OpenGL::Buffers::VertexArray        m_array;
    OpenGL::Buffers::VertexBuffer<float> m_buffer;
    uint32_t                            m_count;
};

auto lines = std::make_shared<Lines>(points);
renderer.Draw(lines, OpenGL::Settings::EPrimitiveMode::LineStrip);
```

`Mesh` does the same for `Geometry::Vertex` data and indices, with the
attributes at locations 0 to 4 (position, texture coordinates, normal,
tangent, bitangent).

### Rendering to a Texture

```cpp
#include "open_gl/buffers/frame_buffer.hpp"

OpenGL::Buffers::FrameBuffer target { 1280, 720 };

target.Bind();
renderer.SetViewPort(0, 0, 1280, 720);
renderer.Clear();
// ... draw ...
target.Unbind();

// Show target.GetRenderTextureId() as a texture, for example with ImGui::Image().
```

`Resize()` reallocates both attachments; call it when the view changes size.

### Textures

```cpp
#include "open_gl/resources/texture.hpp"

using OpenGL::Settings::ETextureFilteringMode;

auto image = OpenGL::Resources::Texture::CreateFromFileUniquePtr(
    "textures/grid.png",
    ETextureFilteringMode::LinearMipmapLinear,   // minification
    ETextureFilteringMode::Linear,               // magnification
    /* generateMipmap = */ true, /* flip = */ true);

if (!image) { /* the file could not be read */ }
image->Bind(0);
```

`CreateColorUniquePtr()` makes a 1×1 texture from one RGBA value, and
`CreateFromMemoryUniquePtr()` from RGBA8 pixels; `UpdateTexture()` replaces
the pixels.

---

## Configuration

| CMake variable | Default | Description |
| --- | --- | --- |
| `OPENGL_REBUILD_THIRDPARTY` | unset | When true, runs `thirdparty/build_dependencies.py` during configuration. |
| `CMAKE_RUNTIME_OUTPUT_DIRECTORY` | set by the parent | Where the GLEW runtime files are copied at configure time. |

The library always compiles as C++17 or newer (`cxx_std_17`); a parent's
`CMAKE_CXX_STANDARD` raises it.

---

## Project Structure

```
OpenGL/
├── .github/workflows/ci.yml   CI: GCC and Clang, C++17 and C++23
├── ci/CMakeLists.txt          Stand-alone build and the include-all check
├── docs/Architecture.md       Design and internals
├── include/open_gl/           Public headers
│   ├── driver.hpp, renderer.hpp
│   ├── buffers/               VertexBuffer, IndexBuffer, VertexArray, FrameBuffer
│   ├── geometry/              Vertex
│   ├── resources/             Shader, Texture, Material, IMesh, Mesh, Model, uniforms
│   └── settings/              Typed GL enums
├── src/                       Implementation, same tree
├── thirdparty/
│   ├── build_dependencies.py  Builds GLEW, unpacks glm and stb
│   └── glew-2.2.0.zip, glm-0.9.9.8.zip, stb.zip
└── CMakeLists.txt
```

New `.cpp` files in `src/` and headers in `include/open_gl/` are picked up
automatically.

---

## Continuous Integration

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) runs on Ubuntu 24.04.
For each of GCC and Clang, and for each of C++17 and C++23, it builds the
dependencies, configures `ci/` with Ninja in Release, builds, and runs
`include_all` to check that the library and GLEW load. There are four jobs.

---

## Dependencies

| Dependency | Version | Role |
| --- | --- | --- |
| [GLEW](https://glew.sourceforge.net/) | 2.2.0 | Loads OpenGL functions; built as a shared library |
| [glm](https://github.com/g-truc/glm) | 0.9.9.8 | Vector and matrix types for uniforms (header only) |
| [stb_image](https://github.com/nothings/stb) | bundled in `stb.zip` | Image loading for `Texture` (header only) |
| OpenGL | system | `find_package(OpenGL)`, linked as `OpenGL::GL` |
