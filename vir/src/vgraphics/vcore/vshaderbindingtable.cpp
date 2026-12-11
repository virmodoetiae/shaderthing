#include "vpch.h"
#include "vgraphics/vcore/vshaderbindingtable.h"
#include "vgraphics/vcore/vopengl/vopenglshaderbindingtable.h"

namespace vir
{

namespace
{

// Unlike TextureBuffer::internalFormatToIsUnsigned.at, also defined for the
// request-only AUTO_* formats (as false)
bool isUnsignedInteger(TextureBuffer::InternalFormat format)
{
    auto it = TextureBuffer::internalFormatToIsUnsigned.find(format);
    return it != TextureBuffer::internalFormatToIsUnsigned.end() && it->second;
}

}

//----------------------------------------------------------------------------//

bool ShaderBindingTable::Entry::accepts
(
    Uniform::Type uniformType,
    TextureBuffer::InternalFormat textureFormat
) const
{
    if (uniformType != type)
        return false;
    if (isSampler())
        return isUnsignedInteger(textureFormat) == isUnsignedInteger(format);
    return
        textureFormat == format ||
        (
            TextureBuffer::internalFormatToShortName.count(textureFormat) > 0 &&
            TextureBuffer::internalFormatToShortName.at(textureFormat) ==
            TextureBuffer::internalFormatToShortName.at(format)
        );
}

//----------------------------------------------------------------------------//

ShaderBindingTable::ShaderBindingTable()
{
    if (!GlobalPtr<Window>::valid())
        return;
    const auto& capabilities = Window::instance()->context()->capabilities();
    explicitBindings_ = capabilities.explicitBindings;
    maxSamplers_ = std::min
    (
        capabilities.maxFragmentSamplers,
        capabilities.maxTextureUnits
    );
    if (capabilities.images)
        maxImages_ = std::min
        (
            capabilities.maxFragmentImages,
            capabilities.maxImageUnits
        );
}

//----------------------------------------------------------------------------//

int ShaderBindingTable::add
(
    const std::string& name,
    Uniform::Type type,
    TextureBuffer::InternalFormat format,
    TextureBuffer::ImageBindMode access
)
{
    if (name.empty() || find(name) != nullptr)
        return -1;
    uint32_t binding = 0;
    if (isSampler(type))
    {
        if (nSamplers_ >= maxSamplers_)
            return -1;
        binding = nSamplers_++;
    }
    else if (isImage(type))
    {
        if
        (
            nImages_ >= maxImages_ ||
            format == TextureBuffer::InternalFormat::Undefined ||
            TextureBuffer::isAuto(format)
        )
            return -1;
        binding = nImages_++;
    }
    else
        return -1;
    entries_.push_back({name, type, format, access, binding, {}});
    return int(binding);
}

//----------------------------------------------------------------------------//

int ShaderBindingTable::add
(
    const WeakPtr<Uniform>& uniform,
    TextureBuffer::InternalFormat format,
    TextureBuffer::ImageBindMode access
)
{
    if (!uniform.valid())
        return -1;
    int binding = add(uniform->name, uniform->type(), format, access);
    if (binding != -1)
        entries_.back().uniform = uniform;
    return binding;
}

//----------------------------------------------------------------------------//

void ShaderBindingTable::clear()
{
    entries_.clear();
    nSamplers_ = 0;
    nImages_ = 0;
}

//----------------------------------------------------------------------------//

const ShaderBindingTable::Entry* ShaderBindingTable::find
(
    const std::string& name
) const
{
    for (const auto& entry : entries_)
    {
        if (entry.name == name)
            return &entry;
    }
    return nullptr;
}

//----------------------------------------------------------------------------//

std::string ShaderBindingTable::shaderSource() const
{
    if (!GlobalPtr<Window>::valid())
        return "";
    switch (Window::instance()->context()->type())
    {
        case GraphicsContext::Type::OpenGL :
            return OpenGLShaderBindingTable::shaderSource(*this);
    }
    return "";
}

//----------------------------------------------------------------------------//

void ShaderBindingTable::unbind(const Entry& entry)
{
    if (!GlobalPtr<Window>::valid())
        return;
    switch (Window::instance()->context()->type())
    {
        case GraphicsContext::Type::OpenGL :
            OpenGLShaderBindingTable::unbind(entry);
            return;
    }
}

//----------------------------------------------------------------------------//

bool ShaderBindingTable::isSampler(Uniform::Type type)
{
    return
        type == Uniform::Type::Sampler2D ||
        type == Uniform::Type::Sampler3D ||
        type == Uniform::Type::SamplerCube;
}

//----------------------------------------------------------------------------//

bool ShaderBindingTable::isImage(Uniform::Type type)
{
    return
        type == Uniform::Type::Image2D ||
        type == Uniform::Type::Image3D ||
        type == Uniform::Type::ImageCube;
}

}
