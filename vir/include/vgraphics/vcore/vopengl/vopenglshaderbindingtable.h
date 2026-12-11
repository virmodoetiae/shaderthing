#ifndef V_OPENGL_SHADER_BINDING_TABLE_H
#define V_OPENGL_SHADER_BINDING_TABLE_H

#include <string>
#include "vgraphics/vcore/vshaderbindingtable.h"

namespace vir
{

// OpenGL implementation of the context-dependent functions of
// ShaderBindingTable
class OpenGLShaderBindingTable
{
public:
    OpenGLShaderBindingTable() = delete;
    // GLSL declarations of all entries of the table
    static std::string shaderSource(const ShaderBindingTable& table);
    // Binds texture 0 to the texture unit of a sampler entry, for the texture
    // target of its type, or no texture to the image unit of an image entry
    static void unbind(const ShaderBindingTable::Entry& entry);
};

}

#endif
