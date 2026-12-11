#include "vpch.h"
#include "vgraphics/vcore/vopengl/vopenglshaderbindingtable.h"

namespace vir
{

std::string OpenGLShaderBindingTable::shaderSource
(
    const ShaderBindingTable& table
)
{
    std::string source;
    for (const auto& entry : table.entries())
    {
        std::string qualifiers;
        if (table.explicitBindings())
            qualifiers = "binding="+std::to_string(entry.binding);
        if (entry.isImage())
        {
            if (!qualifiers.empty())
                qualifiers += ", ";
            // These are the GLSL image format qualifiers, with RGB formats
            // mapped to RGBA ones, as there are no RGB image formats
            qualifiers +=
                TextureBuffer::internalFormatToShortName.at(entry.format);
        }
        if (!qualifiers.empty())
            source += "layout("+qualifiers+") ";
        if (entry.isImage())
        {
            switch (entry.access)
            {
                case TextureBuffer::ImageBindMode::ReadOnly :
                    source += "readonly ";
                    break;
                case TextureBuffer::ImageBindMode::WriteOnly :
                    source += "writeonly ";
                    break;
                case TextureBuffer::ImageBindMode::ReadWrite :
                    break;
            }
        }
        auto isUnsigned =
            TextureBuffer::internalFormatToIsUnsigned.find(entry.format);
        source += "uniform ";
        if
        (
            isUnsigned != TextureBuffer::internalFormatToIsUnsigned.end() &&
            isUnsigned->second
        )
            source += "u";
        source +=
            Shader::uniformTypeToName.at(entry.type)+" "+entry.name+";\n";
    }
    return source;
}

//----------------------------------------------------------------------------//

void OpenGLShaderBindingTable::unbind(const ShaderBindingTable::Entry& entry)
{
    GLenum target = 0;
    switch (entry.type)
    {
        case Uniform::Type::Sampler2D :
            target = GL_TEXTURE_2D;
            break;
        case Uniform::Type::Sampler3D :
            target = GL_TEXTURE_3D;
            break;
        case Uniform::Type::SamplerCube :
            target = GL_TEXTURE_CUBE_MAP;
            break;
        case Uniform::Type::Image2D :
        case Uniform::Type::Image3D :
        case Uniform::Type::ImageCube :
            // The image unit's default state
            glBindImageTexture
            (
                entry.binding,
                0,
                0,
                GL_FALSE,
                0,
                GL_READ_ONLY,
                GL_R8
            );
            return;
        default :
            return;
    }
    glActiveTexture(GL_TEXTURE0+entry.binding);
    glBindTexture(target, 0);
}

}
