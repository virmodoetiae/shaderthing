#ifndef V_SHADER_BINDING_TABLE_H
#define V_SHADER_BINDING_TABLE_H

#include <cstdint>
#include <string>
#include <vector>

#include "vir/include/vpointers.h"
#include "vir/include/vgraphics/vcore/vuniform.h"
#include "vir/include/vgraphics/vcore/vbuffers.h"

namespace vir
{

// Binding points of the opaque uniforms (samplers and images) of a shader
// program, fixed before the program is compiled. Usage:
// 1) add the opaque uniforms the shader is to declare: the table assigns their
//    bindings, i.e., texture units 0, 1, 2... to samplers and image units
//    0, 1, 2... to images, in the order they are added;
// 2) put shaderSource(), the declarations of all said uniforms, in the shader
//    source, like DynamicUniformBuffer::shaderSource();
// 3) create the shader with the table (Shader::create), which keeps a copy of
//    it (Shader::bindingTable()), so that the table always describes the
//    program in use;
// 4) before each draw, for each entry of shader->bindingTable(), bind its
//    texture at entry.binding (as an image with entry.access, if an image),
//    or call unbind(entry) if there is no texture or no compatible one (see
//    Entry::accepts), so that the shader reads zeros rather than whatever was
//    left bound there by a previous draw.
// The declarations carry their bindings (e.g., layout(binding=N)) if the
// context allows it (GraphicsContext::Capabilities::explicitBindings, i.e.,
// OpenGL >= 4.2), as SPIR-V requires. Either way, the shader also assigns the
// bindings by name once linked, which is what makes them work on contexts
// that do not allow it, and is simply redundant on those that do. The bindings
// are a property of the compiled program: they do not have to be set again on
// each draw. Uniform blocks are not part of the table, as their bindings are
// those of their buffers (see DynamicUniformBuffer::setBindingPoint and
// Shader::bindUniformBlock). Texture arrays and bindless textures are not
// supported
class ShaderBindingTable
{
public:

    struct Entry
    {
        // Name of the uniform in the shader source
        std::string                   name;
        // One of the SamplerXX or ImageXX types
        Uniform::Type                 type;
        // Internal format of the textures to be bound to this entry. Selects
        // the declared type (e.g., usampler2D for unsigned integer formats)
        // and, for images, the format qualifier
        TextureBuffer::InternalFormat format;
        // Images only, the access of the shader to the image: sets the memory
        // qualifier (readonly, writeonly or none), and is the mode the image
        // is to be bound with
        TextureBuffer::ImageBindMode  access;
        // Texture unit for samplers, image unit for images
        uint32_t                      binding;
        // Optional, the uniform this entry was made from. Not used by vir
        WeakPtr<Uniform>              uniform;

        bool isSampler() const {return ShaderBindingTable::isSampler(type);}
        bool isImage() const {return ShaderBindingTable::isImage(type);}

        // True if a texture of the given uniform type and internal format can
        // be bound to this entry, i.e., if it would be declared the same way
        // (same type, same signedness for samplers, same format for images)
        bool accepts
        (
            Uniform::Type uniformType,
            TextureBuffer::InternalFormat textureFormat
        ) const;
    };

    // Takes its limits and capabilities from the current context. Without
    // one, all entries are refused
    ShaderBindingTable();

    // Adds an entry and returns its binding, or -1 if the entry is refused,
    // i.e., if the name is empty or already in the table, if the type is not a
    // SamplerXX or ImageXX type, if the fragment stage limit of the type
    // (maxSamplers() or maxImages()) is reached, or if the type is an ImageXX
    // one and images are not supported or the format is not a defined one
    int add
    (
        const std::string& name,
        Uniform::Type type,
        TextureBuffer::InternalFormat format =
            TextureBuffer::InternalFormat::Undefined,
        TextureBuffer::ImageBindMode access =
            TextureBuffer::ImageBindMode::ReadWrite
    );

    // Same as above, with the current name and type of the given uniform,
    // which is kept in the entry
    int add
    (
        const WeakPtr<Uniform>& uniform,
        TextureBuffer::InternalFormat format =
            TextureBuffer::InternalFormat::Undefined,
        TextureBuffer::ImageBindMode access =
            TextureBuffer::ImageBindMode::ReadWrite
    );

    // Removes all entries
    void clear();

    const std::vector<Entry>& entries() const {return entries_;}

    // Returns the entry with the given name, nullptr if there is none
    const Entry* find(const std::string& name) const;

    uint32_t nSamplers() const {return nSamplers_;}
    uint32_t nImages() const {return nImages_;}

    // Max number of sampler and image entries
    uint32_t maxSamplers() const {return maxSamplers_;}
    uint32_t maxImages() const {return maxImages_;}

    // True if shaderSource() writes the bindings in the declarations
    bool explicitBindings() const {return explicitBindings_;}

    // Declarations of all entries in the shading language of the current
    // context, one per line, each terminated by a newline
    std::string shaderSource() const;

    // Leaves no texture bound at the texture unit of a sampler entry (for the
    // texture target of its type), or no image bound at the image unit of an
    // image entry
    static void unbind(const Entry& entry);

    static bool isSampler(Uniform::Type type);
    static bool isImage(Uniform::Type type);

private:

    std::vector<Entry> entries_          = {};
    uint32_t           nSamplers_        = 0;
    uint32_t           nImages_          = 0;
    uint32_t           maxSamplers_      = 0;
    uint32_t           maxImages_        = 0;
    bool               explicitBindings_ = false;
};

}

#endif
