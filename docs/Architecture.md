# OpenGL Architecture

This document describes how the OpenGL library is put together: its layers,
who owns which OpenGL object, how a frame is drawn, and the build. For
building and using the library, see the [README](../README.md).

## Purpose and scope

The library is a thin C++ layer over OpenGL for one program's renderer. It
gives it:

- **Loading**: `Driver` runs `glewInit()` on the current context and can turn
  on debug output.
- **Render state**: `Renderer` sets state with typed enums, reads it back, and
  draws meshes.
- **GPU objects**: classes that create an OpenGL object in their constructor
  and delete it in their destructor: buffers, vertex arrays, framebuffers,
  shader programs and textures.
- **Simple scene data**: `Vertex`, `Mesh`, `Material` and `Model`.

It does not create windows or contexts, load model files, manage a scene, or
track which object is bound. Every call goes to the context that is current
on the calling thread.

## Layers

```mermaid
flowchart TB
    App["Application"]

    subgraph Lib["OpenGL library"]
        Driver["Driver"]
        Renderer["Renderer"]
        subgraph Resources
            Shader["Shader"]
            Texture["Texture"]
            Material["Material"]
            IMesh["IMesh"]
            Mesh["Mesh"]
            Model["Model"]
        end
        subgraph Buffers
            VB["VertexBuffer&lt;T&gt;"]
            IB["IndexBuffer"]
            VA["VertexArray"]
            FB["FrameBuffer"]
        end
        Geometry["Geometry::Vertex"]
        Settings["Settings: typed GL enums"]
    end

    GLEW["GLEW"]
    GL["OpenGL driver (current context)"]
    Stb["stb_image"]
    Glm["glm"]

    App --> Driver
    App --> Renderer
    App --> Resources
    App --> Buffers
    Renderer -->|"Draw()"| IMesh
    Renderer --> Settings
    Mesh -.implements.-> IMesh
    Mesh --> VA
    Mesh --> VB
    Mesh --> IB
    Mesh --> Material
    Mesh --> Geometry
    Model --> Mesh
    Material --> Shader
    Material --> Texture
    Texture --> Stb
    Shader --> Glm
    Driver --> GLEW
    GLEW --> GL
    Renderer --> GL
    Resources --> GL
    Buffers --> GL
```

| Layer | Namespace | Responsibility |
| --- | --- | --- |
| Driver | `OpenGL` | `glewInit()`, the debug message callback, default blend function and cull face. |
| Renderer | `OpenGL` | Render state, `glGet*` queries, pixel reads, draw calls, an 8-bit state mask. |
| Buffers | `OpenGL::Buffers` | Vertex, index and framebuffer objects and vertex arrays. |
| Resources | `OpenGL::Resources` | Shader programs and their uniforms, textures, materials, meshes, models. |
| Geometry | `OpenGL::Geometry` | The `Vertex` layout `Mesh` uses. |
| Settings | `OpenGL::Settings` | `enum class` types whose values are the `GL_*` constants. |

## Source layout

```
include/open_gl/
├── driver.hpp                 Driver
├── renderer.hpp               Renderer
├── buffers/
│   ├── vertex_buffer.hpp/.inl VertexBuffer<T> (template, header only)
│   ├── vertex_array.hpp/.inl  VertexArray, EType; BindAttribute<T> is a template
│   ├── index_buffer.hpp       IndexBuffer
│   └── frame_buffer.hpp       FrameBuffer
├── geometry/vertex.hpp        Vertex
├── resources/
│   ├── shader.hpp             Shader, ShaderInfo
│   ├── uniform_info.hpp       UniformInfo
│   ├── uniform_type.hpp       UniformType
│   ├── texture.hpp            Texture, TextureInfo
│   ├── material.hpp           Material
│   ├── mesh_interface.hpp     IMesh
│   ├── mesh.hpp               Mesh
│   └── model.hpp              Model
└── settings/                  One enum per header
src/                           One .cpp per non-template header, same tree
```

Headers are included as `"open_gl/<path>.hpp"`. The templates' definitions are
in `.inl` files that their header includes at the end. `renderer.hpp` and
`vertex_buffer.inl` include `<GL/glew.h>`, so users of those headers need
GLEW's include folder too. `texture.cpp` is the one translation unit that
defines `STB_IMAGE_IMPLEMENTATION`.

## Object model and ownership

```mermaid
classDiagram
    class Driver {
        +Driver(bool debug)
    }
    class Renderer {
        -uint8_t m_state
        +Clear()
        +SetCapability(ERenderingCapability, bool)
        +Draw(shared_ptr~IMesh~, EPrimitiveMode, instances)
        +FetchGLState() uint8_t
        +ApplyStateMask(uint8_t)
    }
    class IMesh {
        <<interface>>
        +Bind()*
        +Unbind()*
        +GetVertexCount()* uint32_t
        +GetIndexCount()* uint32_t
    }
    class Mesh {
        -VertexArray m_vertexArray
        -shared_ptr~VertexBuffer~ m_vertexBuffer
        -unique_ptr~IndexBuffer~ m_indexBuffer
        -shared_ptr~Material~ m_material
    }
    class Material {
        -shared_ptr~Texture~ m_diffuse
        -bool m_depthTest
        +Bind(shared_ptr~Shader~)
    }
    class Model {
        -list~shared_ptr~Mesh~~ m_meshes
    }
    class Shader {
        -uint32_t m_id
        -list~UniformInfo~ m_uniforms
        -unordered_map m_uniformLocationCache
    }
    class Texture {
        -TextureInfo m_info
    }
    class VertexArray
    class VertexBuffer~T~
    class IndexBuffer
    class FrameBuffer {
        -uint32_t m_bufferId
        -uint32_t m_renderTextureId
        -uint32_t m_depthStencilBufferId
    }

    IMesh <|.. Mesh
    Renderer ..> IMesh : draws
    Mesh *-- VertexArray
    Mesh *-- VertexBuffer
    Mesh *-- IndexBuffer
    Mesh o-- Material
    Model o-- Mesh
    Material o-- Texture
    Material ..> Shader : binds
```

- **One class, one OpenGL object.** Each wrapper creates its object (or, for
  `FrameBuffer`, its three objects) in the constructor and deletes it in the
  destructor, so a wrapper must be destroyed while its context is still
  current.
- **Factories for resources.** `Shader`, `Texture`, `Material` and `Model`
  have private constructors and are made by static `Create...Ptr()`
  functions that return `unique_ptr` (and `shared_ptr` for `Shader`).
  `Texture::CreateFromFileUniquePtr()` returns `nullptr` when the image can't
  be read.
- **Shared resources.** A `Mesh` shares its `Material`, a `Material` its
  diffuse `Texture`, and a `Model` its meshes, through `shared_ptr`. A `Mesh`
  owns its vertex array, vertex buffer and index buffer.
- **No copies.** `Driver`, `Renderer`, `Shader`, `Texture`, `Mesh`, `Model` and
  `IndexBuffer` delete their copy and move operations. `VertexBuffer`,
  `VertexArray` and `FrameBuffer` don't declare them, but copying one would
  delete the same OpenGL object twice: hold them by value in one place or
  through a smart pointer.

## Start-up

```mermaid
sequenceDiagram
    participant App
    participant W as Window library
    participant D as Driver
    participant G as GLEW
    participant GL as OpenGL

    App->>W: create window and context, make it current
    App->>D: Driver(debug)
    D->>G: glewInit()
    G-->>D: GLEW_OK, or throw std::runtime_error
    opt debug and the context has GL_CONTEXT_FLAG_DEBUG_BIT
        D->>GL: enable GL_DEBUG_OUTPUT (synchronous), set the callback
    end
    D->>GL: glBlendFunc(SRC_ALPHA, ONE_MINUS_SRC_ALPHA), glCullFace(BACK)
    App->>App: create Renderer, shaders, buffers, framebuffers
```

GLEW's function pointers are global, so one `Driver` is enough for the
process; create it before any other class of the library calls OpenGL. The
debug callback skips four common NVIDIA notification IDs and prints the rest
to `std::cout`, colored by severity.

## Drawing a frame

```mermaid
sequenceDiagram
    participant App
    participant FB as FrameBuffer
    participant R as Renderer
    participant S as Shader
    participant M as IMesh
    participant GL as OpenGL

    App->>FB: Bind()
    App->>R: SetViewPort(), Clear(), SetCapability(...)
    App->>S: Bind(), SetUniform...()
    App->>R: Draw(mesh, mode, instances)
    R->>M: Bind()
    alt GetIndexCount() > 0
        R->>GL: glDrawElements[Instanced](mode, indices, GL_UNSIGNED_INT)
    else no indices
        R->>GL: glDrawArrays[Instanced](mode, 0, vertices)
    end
    R->>M: Unbind()
    App->>FB: Unbind()
    App->>App: show GetRenderTextureId()
```

- **`Draw()` binds only the mesh.** The shader, its uniforms, textures and
  state are the caller's job. `Material::Bind(shader)` binds the shader and,
  when the shader has a `diffuse` uniform, the diffuse texture to slot 0.
- **Index type.** Indexed meshes always use 32-bit indices.
- **Instancing.** `instances` greater than 1 uses the instanced draw calls; 0
  draws nothing.

### Render state mask

`Renderer` can save and restore five pieces of state in one byte:

| Bit | State |
| --- | --- |
| `0x01` | Depth writing |
| `0x02` | Color writing (red channel taken for all four) |
| `0x04` | Blending |
| `0x08` | Face culling |
| `0x10` | Depth test |
| `0x20`, `0x40` | Cull face: back, front, or both |

`FetchGLState()` reads these from OpenGL. `ApplyStateMask(mask)` changes only
the bits that differ from the last mask it applied, which it keeps in
`m_state`. `m_state` starts at 0 and is not updated by `FetchGLState()` or by
the individual setters, so state changed outside `ApplyStateMask()` can make
it skip a change.

## Shaders and uniforms

- `ShaderInfo` names a vertex shader, a fragment shader and an optional
  geometry shader file. Each is read with exceptions on, compiled, attached,
  linked, validated, then deleted, leaving only the program.
- A missing file, a compile error and a link error each throw
  `std::runtime_error`; compile and link errors carry OpenGL's info log.
- After linking, the constructor lists the active uniforms (`bool`, `int`,
  `float`, `vec2`–`vec4`, `mat4`, `sampler2D`, `samplerCube`) and reads each
  one's current value into `UniformInfo::DefaultValue` (`std::any`).
  `GetUniformInfo(name)` looks one up.
- `SetUniform...()` and `GetUniform...()` look up locations by name and cache
  them, including misses. An unknown name gives location −1, which OpenGL
  ignores. The setters act on the bound program, so call `Bind()` first.

## Buffers and vertex layout

- `VertexBuffer<T>` uploads `elements * sizeof(T)` bytes once, as
  `GL_STATIC_DRAW`. To change the data, create a new buffer.
- `VertexArray`'s constructor leaves the new vertex array bound.
  `BindAttribute()` binds it and the vertex buffer, enables the attribute and
  sets its pointer (not normalized).
- `Mesh` packs each `Vertex` into 14 floats (56 bytes) and binds five
  attributes:

  | Location | Attribute | Floats | Offset |
  | --- | --- | --- | --- |
  | 0 | Position | 3 | 0 |
  | 1 | TexCoords | 2 | 12 |
  | 2 | Normals | 3 | 20 |
  | 3 | Tangent | 3 | 32 |
  | 4 | Bitangent | 3 | 44 |

- `FrameBuffer` has one RGB8 color texture (nearest filtering) and one
  `GL_DEPTH_STENCIL` renderbuffer, attached as both depth and stencil.
  `Resize()` reallocates both; sizes are `uint16_t`. The framebuffer's
  completeness is not checked.

## Textures

All textures are `GL_TEXTURE_2D`, stored as `GL_RGBA8`, with `GL_REPEAT`
wrapping. The first filter is for minification, the second for
magnification. `CreateFromFileUniquePtr()` loads any format stb_image reads
and converts it to RGBA; `flip` flips it vertically for OpenGL's bottom-up
rows. `TextureInfo::Bpp` holds the file's channel count for file textures,
and 32 for the others. `UpdateTexture()` reallocates the texture with new
pixels, at any size, and leaves it bound.

## Build structure

```mermaid
flowchart LR
    Zips["glew-2.2.0.zip, glm-0.9.9.8.zip, stb.zip"] -->|build_dependencies.py| Staged["thirdparty/include, libs, bins"]
    Staged --> Copy["configure: copy bins and libs to CMAKE_RUNTIME_OUTPUT_DIRECTORY"]
    Staged --> Lib["libOpenGL (SHARED)"]
    Src["src/*.cpp, include/open_gl/*"] --> Lib
    SysGL["OpenGL::GL (find_package)"] --> Lib
    Lib --> Parent["Parent project (Visualizer, ci/)"]
```

- **A subdirectory, not a stand-alone project.** `CMakeLists.txt` has no
  `cmake_minimum_required()` or `project()`. The parent adds it with
  `add_subdirectory()`; `ci/CMakeLists.txt` is the smallest such parent.
- **Private include folders.** The `OpenGL` target adds `include/` and
  `thirdparty/include/` as private include folders and links GLEW from
  `thirdparty/bins/` by path. A parent that includes the library's headers
  adds both folders itself; the Visualizer adds them as `SYSTEM PUBLIC` and
  defines `GLEW_NO_GLU`.
- **Runtime files at configure time.** GLEW's runtime and import libraries
  are copied to `CMAKE_RUNTIME_OUTPUT_DIRECTORY` with `file(COPY)` while CMake
  configures, so that folder must be a plain path, without generator
  expressions.
- **Language level.** `cxx_std_17` is a private compile feature; a parent can
  raise the standard. CI builds both C++17 and C++23.
- **No warnings policy or clang-tidy.** Unlike Window and UI, the library sets
  no warning flags of its own; a parent applies its own to its own targets.

## Testing strategy

| Level | What | Needs |
| --- | --- | --- |
| Build | Every public header compiles on its own as C++17 and C++23, with GCC and Clang. | Nothing |
| Link and load | `include_all` links to the library and GLEW and starts. | The built GLEW |
| In use | The Visualizer's smoke run creates a context and renders through the library. | A display or Xvfb |

The library has no unit tests of its own.

## Known constraints

- **One context, one thread.** Objects belong to the context that was current
  when they were made and must be used and destroyed with it current.
- **Bindings are left as they are.** Constructors and `UpdateTexture()` leave
  objects bound; draw code should bind what it needs rather than assume.
- **`Material::HasDepthTest()` is advisory.** It stores a flag; nothing in the
  library applies it.
- **`Settings::EProjectionMode` is unused** by the library and is there for
  callers' cameras.
- **Spelling.** The comparison enum is `EComparaisonAlgorithm`, and its
  not-equal value is `Notequal`; renaming them would break callers.
