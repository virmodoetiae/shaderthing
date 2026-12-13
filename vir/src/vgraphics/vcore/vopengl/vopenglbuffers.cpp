#include "vpch.h"
#include "vgraphics/vcore/vopengl/vopenglbuffers.h"
#include "vgraphics/vcore/vopengl/vopenglmisc.h"

namespace vir
{

GLint OpenGLInternalFormat(TextureBuffer::InternalFormat internalFormat)
{
    switch (internalFormat)
    {
        case TextureBuffer::InternalFormat::R_UNI_8 :
            return GL_R8;
        case TextureBuffer::InternalFormat::R_UI_8 :
            return GL_R8UI;
        case TextureBuffer::InternalFormat::R_UI_32 :
            return GL_R32UI;
        case TextureBuffer::InternalFormat::R_SF_32 :
            return GL_R32F;
        case TextureBuffer::InternalFormat::RG_UNI_8 :
            return GL_RG8;
        case TextureBuffer::InternalFormat::RG_UI_8 :
            return GL_RG8UI;
        case TextureBuffer::InternalFormat::RG_UI_32 :
            return GL_RG32UI;
        case TextureBuffer::InternalFormat::RG_SF_32 :
            return GL_RG32F;
        case TextureBuffer::InternalFormat::RGB_UNI_8 :
            return GL_RGB8;
        case TextureBuffer::InternalFormat::RGB_UI_8 :
            return GL_RGB8UI;
        case TextureBuffer::InternalFormat::RGB_UI_32 :
            return GL_RGB32UI;
        case TextureBuffer::InternalFormat::RGB_SF_32 :
            return GL_RGB32F;
        case TextureBuffer::InternalFormat::RGBA_UNI_8 :
            return GL_RGBA8;
        case TextureBuffer::InternalFormat::RGBA_UI_8 :
            return GL_RGBA8UI;
        case TextureBuffer::InternalFormat::RGBA_UI_32 :
            return GL_RGBA32UI;
        case TextureBuffer::InternalFormat::RGBA_SF_32 :
            return GL_RGBA32F;
        case TextureBuffer::InternalFormat::Undefined :
        default : // AUTO_* formats, which no texture has
            return 0;
    }
    return 0;
}

GLint OpenGLFormat(TextureBuffer::InternalFormat internalFormat)
{
    switch (internalFormat)
    {
        case TextureBuffer::InternalFormat::R_UNI_8 :
            return GL_RED;
        case TextureBuffer::InternalFormat::R_UI_8 :
            return GL_RED_INTEGER;
        case TextureBuffer::InternalFormat::R_UI_32 :
            return GL_RED_INTEGER;
        case TextureBuffer::InternalFormat::R_SF_32 :
            return GL_RED;
        case TextureBuffer::InternalFormat::RG_UNI_8 :
            return GL_RG;
        case TextureBuffer::InternalFormat::RG_UI_8 :
            return GL_RG_INTEGER;
        case TextureBuffer::InternalFormat::RG_UI_32 :
            return GL_RG_INTEGER;
        case TextureBuffer::InternalFormat::RG_SF_32 :
            return GL_RG;
        case TextureBuffer::InternalFormat::RGB_UNI_8 :
            return GL_RGB;
        case TextureBuffer::InternalFormat::RGB_UI_8 :
            return GL_RGB_INTEGER;
        case TextureBuffer::InternalFormat::RGB_UI_32 :
            return GL_RGB_INTEGER;
        case TextureBuffer::InternalFormat::RGB_SF_32 :
            return GL_RGB;
        case TextureBuffer::InternalFormat::RGBA_UNI_8 :
            return GL_RGBA;
        case TextureBuffer::InternalFormat::RGBA_UI_8 :
            return GL_RGBA_INTEGER;
        case TextureBuffer::InternalFormat::RGBA_UI_32 :
            return GL_RGBA_INTEGER;
        case TextureBuffer::InternalFormat::RGBA_SF_32 :
            return GL_RGBA;
        case TextureBuffer::InternalFormat::Undefined :
        default : // AUTO_* formats, which no texture has
            return 0;
    }
    return 0;
}

GLint OpenGLType(TextureBuffer::InternalFormat internalFormat)
{
    switch (internalFormat)
    {
        case TextureBuffer::InternalFormat::R_UNI_8 :
        case TextureBuffer::InternalFormat::R_UI_8 :
        case TextureBuffer::InternalFormat::RG_UNI_8 :
        case TextureBuffer::InternalFormat::RG_UI_8 :
        case TextureBuffer::InternalFormat::RGB_UNI_8 :
        case TextureBuffer::InternalFormat::RGB_UI_8 :
        case TextureBuffer::InternalFormat::RGBA_UNI_8 :
        case TextureBuffer::InternalFormat::RGBA_UI_8 :
            return GL_UNSIGNED_BYTE;
        case TextureBuffer::InternalFormat::R_UI_32 :
        case TextureBuffer::InternalFormat::RG_UI_32 :
        case TextureBuffer::InternalFormat::RGB_UI_32 :
        case TextureBuffer::InternalFormat::RGBA_UI_32 :
            return GL_UNSIGNED_INT;
        case TextureBuffer::InternalFormat::R_SF_32 :
        case TextureBuffer::InternalFormat::RG_SF_32 :
        case TextureBuffer::InternalFormat::RGB_SF_32 :
        case TextureBuffer::InternalFormat::RGBA_SF_32 :
            return GL_FLOAT;
        case TextureBuffer::InternalFormat::Undefined :
        default : // AUTO_* formats, which no texture has
            return 0;
    }
    return 0;
}

GLint OpenGLImageBindMode(TextureBuffer::ImageBindMode mode)
{
    switch (mode)
    {
        case TextureBuffer::ImageBindMode::ReadOnly :
            return GL_READ_ONLY;
        case TextureBuffer::ImageBindMode::WriteOnly :
            return GL_WRITE_ONLY;
        case TextureBuffer::ImageBindMode::ReadWrite :
            return GL_READ_WRITE;
    }
    return 0;
}

const std::unordered_map<TextureBuffer::WrapMode, GLint> wrapModeToGLint_ = 
{
    {TextureBuffer::WrapMode::ClampToBorder, GL_CLAMP_TO_BORDER},
    {TextureBuffer::WrapMode::ClampToEdge, GL_CLAMP_TO_EDGE},
    {TextureBuffer::WrapMode::Repeat, GL_REPEAT},
    {TextureBuffer::WrapMode::MirroredRepeat, GL_MIRRORED_REPEAT}
};

const std::unordered_map<uint32_t, GLint> wrapIndexToGLint_ = 
{
    {0, GL_TEXTURE_WRAP_S},
    {1, GL_TEXTURE_WRAP_T},
    {2, GL_TEXTURE_WRAP_R}
};

const std::unordered_map<TextureBuffer::FilterMode, GLint> filterModeToGLint_ = 
{
    {TextureBuffer::FilterMode::Nearest, GL_NEAREST},
    {TextureBuffer::FilterMode::Linear, GL_LINEAR},
    {TextureBuffer::FilterMode::NearestMipmapNearest,GL_NEAREST_MIPMAP_NEAREST},
    {TextureBuffer::FilterMode::NearestMipmapLinear, GL_NEAREST_MIPMAP_LINEAR},
    {TextureBuffer::FilterMode::LinearMipmapNearest, GL_LINEAR_MIPMAP_NEAREST},
    {TextureBuffer::FilterMode::LinearMipmapLinear, GL_LINEAR_MIPMAP_LINEAR}
};

// An integer (i.e., non-normalized unsigned) texture is incomplete, and thus
// unusable by samplers (e.g., texture returns zeros), with any filter other
// than Nearest, as integer formats are not filterable. Also, their mipmaps
// cannot be generated by glGenerateMipmap
static bool isFilterModeSupported
(
    bool isInternalFormatUnsigned,
    TextureBuffer::FilterMode mode
)
{
    return
        !isInternalFormatUnsigned || 
        mode == TextureBuffer::FilterMode::Nearest;
}

// Leaves no image bound at an image unit, i.e., resets it to its default state
static void unbindImageUnit(uint32_t unit)
{
    glBindImageTexture
    (
        unit,
        0,
        0,
        GL_FALSE,
        0,
        GL_READ_ONLY,
        GL_R8
    );
}

//----------------------------------------------------------------------------//
// Texture2D buffer ----------------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLTextureBuffer2D::OpenGLTextureBuffer2D
(
    const unsigned char* data, 
    uint32_t width,
    uint32_t height,
    InternalFormat internalFormat
) : 
TextureBuffer2D(data, width, height, internalFormat)
{
    if 
    (
        width*height == 0 || 
        internalFormat == InternalFormat::Undefined || 
        isAuto(internalFormat)
    )
        throw std::runtime_error
        (
            "OpenGLTextureBuffer2D - invalid dimensions or internal format"
        );
    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_2D, id_);
    float borderColor[] = { 0.0f, 0.0f, 0.0f, 0.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    for (int i=0;i<2;i++)
        glTexParameteri
        (
            GL_TEXTURE_2D, 
            wrapIndexToGLint_.at(i), 
            wrapModeToGLint_.at(wrapModes_[i])
        );
    // See isFilterModeSupported
    if (isInternalFormatUnsigned())
    {
        magFilterMode_ = FilterMode::Nearest;
        minFilterMode_ = FilterMode::Nearest;
    }
    // Zoom in filter
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
        filterModeToGLint_.at(magFilterMode_));
    // Zoom out filter
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
        filterModeToGLint_.at(minFilterMode_));

    // Create texture
    GLint glFormat = OpenGLFormat(internalFormat);
    bool resetAlignment = false;
    if (glFormat != GL_RGBA && glFormat != GL_RGBA_INTEGER)
    {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        resetAlignment = true;
    }
    else
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4); // 4 Is default
    GLint glInternalFormat = OpenGLInternalFormat(internalFormat);
    glTexImage2D
    (
        GL_TEXTURE_2D, 
        0, 
        glInternalFormat, // GL_RGB8UI
        width, 
        height, 
        0, 
        glFormat, // GL_RGBA_INTEGER
        OpenGLType(internalFormat), // GL_UNSIGNED_BYTE
        data
    );
    if (resetAlignment)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    
    // Swizzling setting
    if (nChannels_ == 1) 
    {
        GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_ONE};
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
    }
    else if (nChannels_ == 2) 
    {
        GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_GREEN};
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
    }
    else if (nChannels_ == 3)
    {
        GLint swizzleMask[] = {GL_RED, GL_GREEN, GL_BLUE, GL_ONE};
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
    }
    // The full mip chain goes down to 1x1, i.e., it is determined by the
    // larger dimension
    int maxLevel = std::floor(std::log2(std::max(width, height)));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, maxLevel);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    width_ = width;
    height_ = height;
    nChannels_ = TextureBuffer::nChannels(internalFormat);
    internalFormat_ = internalFormat;
}

OpenGLTextureBuffer2D::~OpenGLTextureBuffer2D()
{
    glDeleteTextures(1, &id_);
}

void OpenGLTextureBuffer2D::setWrapMode
(
    uint32_t index,
    TextureBuffer::WrapMode mode
)
{
    glBindTexture(GL_TEXTURE_2D, id_);
    glTexParameteri
    (
        GL_TEXTURE_2D, 
        wrapIndexToGLint_.at(index), 
        wrapModeToGLint_.at(mode)
    );
    wrapModes_[index] = mode;
    glBindTexture(GL_TEXTURE_2D, 0);
}

void OpenGLTextureBuffer2D::setMagFilterMode
(
    TextureBuffer::FilterMode mode
)
{
    if (!isFilterModeSupported(isInternalFormatUnsigned(), mode))
        return;
    glBindTexture(GL_TEXTURE_2D, id_);
    glTexParameteri
    (
        GL_TEXTURE_2D, 
        GL_TEXTURE_MAG_FILTER, 
        filterModeToGLint_.at(mode)
    );
    magFilterMode_ = mode;
    glBindTexture(GL_TEXTURE_2D, 0);
}

void OpenGLTextureBuffer2D::setMinFilterMode
(
    TextureBuffer::FilterMode mode
)
{
    if (!isFilterModeSupported(isInternalFormatUnsigned(), mode))
        return;

    glBindTexture(GL_TEXTURE_2D, id_);
    if 
    (
        mode != TextureBuffer::FilterMode::Nearest &&
        mode != TextureBuffer::FilterMode::Linear
    )
        glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri
    (
        GL_TEXTURE_2D, 
        GL_TEXTURE_MIN_FILTER, 
        filterModeToGLint_.at(mode)
    );
    minFilterMode_ = mode;
    glBindTexture(GL_TEXTURE_2D, 0);
}

void OpenGLTextureBuffer2D::bind(uint32_t unit)
{
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D, id_);
    textureUnit_ = unit;
}

void OpenGLTextureBuffer2D::bindImage
(
    uint32_t unit, 
    uint32_t level, 
    ImageBindMode mode
)
{
    glBindImageTexture
    (
        unit, 
        id_, 
        level, 
        GL_FALSE, 
        0, 
        OpenGLImageBindMode(mode), 
        OpenGLInternalFormat(internalFormat_)
    );
    imageUnit_ = unit;
}

void OpenGLTextureBuffer2D::unbind()
{
    if (textureUnit_ == -1)
        return;
    glActiveTexture(GL_TEXTURE0+textureUnit_);
    glBindTexture(GL_TEXTURE_2D, 0);
    textureUnit_ = -1;
}

void OpenGLTextureBuffer2D::unbindImage()
{
    if (imageUnit_ == -1)
        return;
    unbindImageUnit(imageUnit_);
    imageUnit_ = -1;
}

#define READ_DATA(id, dataType, glDataType)                                 \
    unsigned int size = width_*height_*nChannels_;                          \
    GLint glFormat = OpenGLFormat(internalFormat_);                         \
    bool resetAlignment = false;                                            \
    if (glFormat != GL_RGBA && glFormat != GL_RGBA_INTEGER)                 \
    {                                                                       \
        glPixelStorei(GL_PACK_ALIGNMENT, 1);                                \
        resetAlignment = true;                                              \
    }                                                                       \
    else                                                                    \
        glPixelStorei(GL_PACK_ALIGNMENT, 4);                                \
    if (allocate)                                                           \
        data = new dataType[size];                                          \
    glBindTexture(GL_TEXTURE_2D, id);                                       \
    glGetTexImage(GL_TEXTURE_2D, 0, glFormat, glDataType, data);            \
    glBindTexture(GL_TEXTURE_2D, 0);                                        \
    if (resetAlignment)                                                     \
        glPixelStorei(GL_PACK_ALIGNMENT, 4);

void OpenGLTextureBuffer2D::readData(unsigned char*& data, bool allocate)
{
    READ_DATA(id_, unsigned char, GL_UNSIGNED_BYTE)
}

void OpenGLTextureBuffer2D::readData(unsigned int*& data, bool allocate)
{
    READ_DATA(id_, unsigned int, GL_UNSIGNED_INT)
}

void OpenGLTextureBuffer2D::readData(float*& data, bool allocate)
{
    READ_DATA(id_, float, GL_FLOAT)
}

void OpenGLTextureBuffer2D::updateMipmap(bool onlyIfRequiredByFilterMode)
{
    if 
    (
        onlyIfRequiredByFilterMode &&
        (
            minFilterMode_ == FilterMode::Nearest ||
            minFilterMode_ == FilterMode::Linear
        )
    )
        return;
    glBindTexture(GL_TEXTURE_2D, id_);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
}

//----------------------------------------------------------------------------//
// Animated 2D textue buffer -------------------------------------------------//
//----------------------------------------------------------------------------//

uint32_t OpenGLAnimatedTextureBuffer2D::nextFreeId_ = 0;

OpenGLAnimatedTextureBuffer2D::OpenGLAnimatedTextureBuffer2D
(
    const unsigned char* data, 
    uint32_t width,
    uint32_t height,
    uint32_t nFrames,
    InternalFormat internalFormat
) : AnimatedTextureBuffer2D(data, width, height, nFrames, internalFormat)
{
    if 
    (
        width*height == 0 || 
        internalFormat == InternalFormat::Undefined || 
        isAuto(internalFormat)
    )
        throw std::runtime_error
        (
            "OpenGLAnimatedTextureBuffer2D - invalid dimensions or internal format"
        );
    id_ = OpenGLAnimatedTextureBuffer2D::nextFreeId_++;
    width_ = width;
    height_ = height;
    nChannels_ = TextureBuffer::nChannels(internalFormat);
    internalFormat_ = internalFormat;
    auto frameSize = width*height*nChannels_;
    if (frames_.size() != nFrames)
    {
        for (uint32_t i=0; i<frames_.size(); i++)
            delete frames_[i];
        frames_.resize(nFrames);
    }
    for (uint32_t i=0; i<nFrames; i++)
    {
        frames_[i] = 
            new OpenGLTextureBuffer2D
            (
                &(data[i*frameSize]),
                width,
                height,
                internalFormat
            );
    }
    frameIndex_ = 0;
    frame_ = frames_[frameIndex_];
}

OpenGLAnimatedTextureBuffer2D::OpenGLAnimatedTextureBuffer2D
(
    std::vector<TextureBuffer2D*>& frames,
    bool gainFrameOwnership
) : AnimatedTextureBuffer2D(frames, gainFrameOwnership)
{}

OpenGLAnimatedTextureBuffer2D::~OpenGLAnimatedTextureBuffer2D()
{}

void OpenGLAnimatedTextureBuffer2D::setWrapMode
(
    uint32_t index,
    TextureBuffer::WrapMode mode
)
{
    for (auto* frame : frames_)
        frame->setWrapMode(index, mode);
    wrapModes_[index] = mode;
}

void OpenGLAnimatedTextureBuffer2D::setMagFilterMode
(
    TextureBuffer::FilterMode mode
)
{
    for (auto* frame : frames_)
        frame->setMagFilterMode(mode);
    magFilterMode_ = mode;
}

void OpenGLAnimatedTextureBuffer2D::setMinFilterMode
(
    TextureBuffer::FilterMode mode
)
{
    for (auto* frame : frames_)
        frame->setMinFilterMode(mode);
    minFilterMode_ = mode;
}

void OpenGLAnimatedTextureBuffer2D::bind(uint32_t unit)
{
    if (frame_ == nullptr)
        return;
    frame_->bind(unit);
    textureUnit_ = unit;
}

void OpenGLAnimatedTextureBuffer2D::bindImage
(
    uint32_t unit,
    uint32_t level,
    ImageBindMode mode
)
{
    // id_ is not that of a texture, but a mere counter, see nextFreeId_
    if (frame_ == nullptr)
        return;
    frame_->bindImage(unit, level, mode);
    imageUnit_ = unit;
}

void OpenGLAnimatedTextureBuffer2D::unbind()
{
    // Not via frame_, as the frames of this animation might be other
    // TextureBuffer2Ds, which might have been deleted before this animation
    if (textureUnit_ == -1)
        return;
    glActiveTexture(GL_TEXTURE0+textureUnit_);
    glBindTexture(GL_TEXTURE_2D, 0);
    textureUnit_ = -1;
}

void OpenGLAnimatedTextureBuffer2D::unbindImage()
{
    // Not via frame_, which might have been deleted already (see unbind)
    if (imageUnit_ == -1)
        return;
    unbindImageUnit(imageUnit_);
    imageUnit_ = -1;
}

void OpenGLAnimatedTextureBuffer2D::readData(unsigned char*& data, bool allocate)
{
    READ_DATA(frame_->id(), unsigned char, GL_UNSIGNED_BYTE)
}

void OpenGLAnimatedTextureBuffer2D::readData(unsigned int*& data, bool allocate)
{
    READ_DATA(frame_->id(), unsigned int, GL_UNSIGNED_INT)
}

void OpenGLAnimatedTextureBuffer2D::readData(float*& data, bool allocate)
{
    READ_DATA(frame_->id(), float, GL_FLOAT)
}

void OpenGLAnimatedTextureBuffer2D::updateMipmap(bool onlyIfRequiredByFilterMode)
{
    // For simplicity, only regenerate the mipmap of the current frame
    if 
    (
        onlyIfRequiredByFilterMode &&
        (
            minFilterMode_ == FilterMode::Nearest ||
            minFilterMode_ == FilterMode::Linear
        )
    )
        return;
    frame_->updateMipmap();
}

//----------------------------------------------------------------------------//
// CubeMap buffer ------------------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLCubeMapBuffer::OpenGLCubeMapBuffer
(
    const unsigned char* faceData[6], 
    uint32_t width,
    uint32_t height,
    InternalFormat internalFormat
)
{
    if 
    (
        internalFormat == InternalFormat::Undefined || 
        isAuto(internalFormat) ||
        width*height == 0
    )
        throw std::runtime_error
        (
            "OpenGLCubeMapBuffer - invalid dimensions or internal format"
        );
    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id_);
    GLint glFormat = OpenGLFormat(internalFormat);
    bool resetAlignment = false;
    if (glFormat != GL_RGBA && glFormat != GL_RGBA_INTEGER)
    {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        resetAlignment = true;
    }
    else
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4); // 4 Is default
    GLint glInternalFormat = OpenGLInternalFormat(internalFormat);
    for (unsigned int i = 0; i < 6; i++)
        glTexImage2D
        (
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 
            0, 
            glInternalFormat, 
            width, 
            height, 
            0, 
            glFormat, 
            OpenGLType(internalFormat), 
            faceData[i]
        );
    if (resetAlignment)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    // Swizzling setting, as for 2D textures (R as grey, RG as grey + alpha)
    const uint32_t nChannels = TextureBuffer::nChannels(internalFormat);
    if (nChannels == 1)
    {
        GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_ONE};
        glTexParameteriv
        (
            GL_TEXTURE_CUBE_MAP, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask
        );
    }
    else if (nChannels == 2)
    {
        GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_GREEN};
        glTexParameteriv
        (
            GL_TEXTURE_CUBE_MAP, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask
        );
    }
    else if (nChannels == 3)
    {
        GLint swizzleMask[] = {GL_RED, GL_GREEN, GL_BLUE, GL_ONE};
        glTexParameteriv
        (
            GL_TEXTURE_CUBE_MAP, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask
        );
    }
    // See isFilterModeSupported
    auto filterMode =
        internalFormatToIsUnsigned.at(internalFormat) ?
        FilterMode::Nearest :
        FilterMode::Linear;
    // Zoom in filter
    magFilterMode_ = filterMode;
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER,
        filterModeToGLint_.at(magFilterMode_));
    // Zoom out filter
    minFilterMode_ = filterMode;
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, 
        filterModeToGLint_.at(minFilterMode_));
    float borderColor[] = { 0.0f, 0.0f, 0.0f, 0.0f };
    glTexParameterfv(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BORDER_COLOR, borderColor);
    for (int i=0;i<3;i++)
    {
        wrapModes_[i] = WrapMode::ClampToEdge;
        glTexParameteri
        (
            GL_TEXTURE_CUBE_MAP, 
            wrapIndexToGLint_.at(i), 
            wrapModeToGLint_.at(wrapModes_[i])
        );
    }
    int maxLevel = std::floor(std::log2(std::max(width, height)));
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, maxLevel);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    width_ = width;
    height_ = height;
    nChannels_ = TextureBuffer::nChannels(internalFormat);
    internalFormat_ = internalFormat;
}

OpenGLCubeMapBuffer::~OpenGLCubeMapBuffer()
{
    glDeleteTextures(1, &id_);
}

void OpenGLCubeMapBuffer::bind(uint32_t unit)
{
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id_);
    textureUnit_ = unit;
}

void OpenGLCubeMapBuffer::bindImage
(
    uint32_t unit, 
    uint32_t level, 
    ImageBindMode mode
)
{
    glBindImageTexture
    (
        unit, 
        id_, 
        level, 
        GL_TRUE, 
        0, 
        OpenGLImageBindMode(mode), 
        OpenGLInternalFormat(internalFormat_)
    );
    imageUnit_ = unit;
}

void OpenGLCubeMapBuffer::unbind()
{
    if (textureUnit_ == -1)
        return;
    glActiveTexture(GL_TEXTURE0+textureUnit_);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    textureUnit_ = -1;
}

void OpenGLCubeMapBuffer::unbindImage()
{
    if (imageUnit_ == -1)
        return;
    unbindImageUnit(imageUnit_);
    imageUnit_ = -1;
}

void OpenGLCubeMapBuffer::setWrapMode
(
    uint32_t index,
    TextureBuffer::WrapMode mode
)
{
    glBindTexture(GL_TEXTURE_CUBE_MAP, id_);    
    glTexParameteri
    (
        GL_TEXTURE_CUBE_MAP, 
        wrapIndexToGLint_.at(index), 
        wrapModeToGLint_.at(mode)
    );
    wrapModes_[index] = mode;
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void OpenGLCubeMapBuffer::setMagFilterMode
(
    TextureBuffer::FilterMode mode
)
{
    if (!isFilterModeSupported(isInternalFormatUnsigned(), mode))
        return;
    glBindTexture(GL_TEXTURE_CUBE_MAP, id_);
    glTexParameteri
    (
        GL_TEXTURE_CUBE_MAP, 
        GL_TEXTURE_MAG_FILTER, 
        filterModeToGLint_.at(mode)
    );
    magFilterMode_ = mode;
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void OpenGLCubeMapBuffer::setMinFilterMode

(
    TextureBuffer::FilterMode mode
)
{
    if (!isFilterModeSupported(isInternalFormatUnsigned(), mode))
        return;
    glBindTexture(GL_TEXTURE_CUBE_MAP, id_);
    if 
    (
        mode != TextureBuffer::FilterMode::Nearest &&
        mode != TextureBuffer::FilterMode::Linear
    )
        glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    glTexParameteri
    (
        GL_TEXTURE_CUBE_MAP, 
        GL_TEXTURE_MIN_FILTER, 
        filterModeToGLint_.at(mode)
    );
    minFilterMode_ = mode;
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

// Read back all six faces of a cube map, one after the other in the order
// +X, -X, +Y, -Y, +Z, -Z (GL_TEXTURE_CUBE_MAP_POSITIVE_X + i), that is
// 6*width*height*nChannels values in total. Each face starts from its top
// row, as in OpenGL's cube map convention (the layout the constructor
// uploads, with stbi_set_flip_vertically_on_load(false))
template<typename DataType>
void readCubeMapFaces
(
    GLuint id,
    uint32_t width,
    uint32_t height,
    TextureBuffer::InternalFormat internalFormat,
    DataType*& data,
    bool allocate,
    GLenum glDataType
)
{
    const size_t faceSize =
        size_t(width)*height*TextureBuffer::nChannels(internalFormat);
    if (allocate)
        data = new DataType[6*faceSize];
    const GLint glFormat = OpenGLFormat(internalFormat);
    // Tightly packed rows: RGB (and R, RG) rows needn't be a multiple of 4
    // bytes, and the caller's buffer has no room for padding
    GLint previousAlignment = 4;
    glGetIntegerv(GL_PACK_ALIGNMENT, &previousAlignment);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);
    for (int i=0; i<6; i++)
        glGetTexImage
        (
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
            0,
            glFormat,
            glDataType,
            data + i*faceSize
        );
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, previousAlignment);
}

void OpenGLCubeMapBuffer::readData(unsigned char*& data, bool allocate)
{
    readCubeMapFaces
    (
        id_, width_, height_, internalFormat_, data, allocate, GL_UNSIGNED_BYTE
    );
}

void OpenGLCubeMapBuffer::readData(unsigned int*& data, bool allocate)
{
    readCubeMapFaces
    (
        id_, width_, height_, internalFormat_, data, allocate, GL_UNSIGNED_INT
    );
}

void OpenGLCubeMapBuffer::readData(float*& data, bool allocate)
{
    readCubeMapFaces
    (
        id_, width_, height_, internalFormat_, data, allocate, GL_FLOAT
    );
}

void OpenGLCubeMapBuffer::updateMipmap(bool onlyIfRequiredByFilterMode)
{
    if 
    (
        onlyIfRequiredByFilterMode &&
        (
            minFilterMode_ == FilterMode::Nearest ||
            minFilterMode_ == FilterMode::Linear
        )
    )
        return;
    glBindTexture(GL_TEXTURE_CUBE_MAP, id_);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

//----------------------------------------------------------------------------//
// Texture3D buffer ----------------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLTextureBuffer3D::OpenGLTextureBuffer3D
(
    const unsigned char* data, 
    uint32_t width,
    uint32_t height,
    uint32_t depth,
    InternalFormat internalFormat
) : 
TextureBuffer3D(data, width, height, depth, internalFormat)
{
    if 
    (
        width*height*depth == 0 || 
        internalFormat == InternalFormat::Undefined || 
        isAuto(internalFormat)
    )
        throw std::runtime_error
        (
            "OpenGLTextureBuffer3D - invalid dimensions or internal format"
        );
    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_3D, id_);
    float borderColor[] = { 0.0f, 0.0f, 0.0f, 0.0f };
    glTexParameterfv(GL_TEXTURE_3D, GL_TEXTURE_BORDER_COLOR, borderColor);
    for (int i=0;i<3;i++)
        glTexParameteri
        (
            GL_TEXTURE_3D, 
            wrapIndexToGLint_.at(i), 
            wrapModeToGLint_.at(wrapModes_[i])
        );
    // See isFilterModeSupported
    if (isInternalFormatUnsigned())
    {
        magFilterMode_ = FilterMode::Nearest;
        minFilterMode_ = FilterMode::Nearest;
    }
    // Zoom in filter
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER,
        filterModeToGLint_.at(magFilterMode_));
    // Zoom out filter
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER,
        filterModeToGLint_.at(minFilterMode_));

    // Create texture
    GLint glFormat = OpenGLFormat(internalFormat);
    bool resetAlignment = false;
    if (glFormat != GL_RGBA && glFormat != GL_RGBA_INTEGER)
    {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        resetAlignment = true;
    }
    else
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4); // 4 Is default
    GLint glInternalFormat = OpenGLInternalFormat(internalFormat);
    glTexImage3D
    (
        GL_TEXTURE_3D, 
        0, 
        glInternalFormat, // GL_RGB8UI
        width, 
        height, 
        depth,
        0, 
        glFormat, // GL_RGBA_INTEGER
        OpenGLType(internalFormat), // GL_UNSIGNED_BYTE
        data
    );
    if (resetAlignment)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    
    // Swizzling setting
    if (nChannels_ == 1) 
    {
        GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_ONE};
        glTexParameteriv(GL_TEXTURE_3D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
    }
    else if (nChannels_ == 2) 
    {
        GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_GREEN};
        glTexParameteriv(GL_TEXTURE_3D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
    }
    else if (nChannels_ == 3)
    {
        GLint swizzleMask[] = {GL_RED, GL_GREEN, GL_BLUE, GL_ONE};
        glTexParameteriv(GL_TEXTURE_3D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
    }
    int maxLevel = 
        std::floor(std::log2(std::max(std::max(width, height), depth)));
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAX_LEVEL, maxLevel);
    // Better not to generate mipmaps by default due to the weird observed RAM 
    // usage after they are created (magic driver issues...? Who knows?)
    //glGenerateMipmap(GL_TEXTURE_3D);
    glBindTexture(GL_TEXTURE_3D, 0);
    width_ = width;
    height_ = height;
    depth_ = depth;
    nChannels_ = TextureBuffer::nChannels(internalFormat);
    internalFormat_ = internalFormat;
}

OpenGLTextureBuffer3D::~OpenGLTextureBuffer3D()
{
    glDeleteTextures(1, &id_);
}

uint32_t OpenGLTextureBuffer3D::maxSideSize()
{
    GLint size;
    glGetIntegerv(GL_MAX_3D_TEXTURE_SIZE, &size);
    return size;
}

void OpenGLTextureBuffer3D::setWrapMode
(
    uint32_t index,
    TextureBuffer::WrapMode mode
)
{
    glBindTexture(GL_TEXTURE_3D, id_);
    glTexParameteri
    (
        GL_TEXTURE_3D, 
        wrapIndexToGLint_.at(index), 
        wrapModeToGLint_.at(mode)
    );
    wrapModes_[index] = mode;
    glBindTexture(GL_TEXTURE_3D, 0);
}

void OpenGLTextureBuffer3D::setMagFilterMode
(
    TextureBuffer::FilterMode mode
)
{
    if (!isFilterModeSupported(isInternalFormatUnsigned(), mode))
        return;
    glBindTexture(GL_TEXTURE_3D, id_);
    glTexParameteri
    (
        GL_TEXTURE_3D, 
        GL_TEXTURE_MAG_FILTER, 
        filterModeToGLint_.at(mode)
    );
    magFilterMode_ = mode;
    glBindTexture(GL_TEXTURE_3D, 0);
}

void OpenGLTextureBuffer3D::setMinFilterMode
(
    TextureBuffer::FilterMode mode
)
{
    if (!isFilterModeSupported(isInternalFormatUnsigned(), mode))
        return;

    glBindTexture(GL_TEXTURE_3D, id_);
    if 
    (
        mode != TextureBuffer::FilterMode::Nearest &&
        mode != TextureBuffer::FilterMode::Linear
    )
        glGenerateMipmap(GL_TEXTURE_3D);
    glTexParameteri
    (
        GL_TEXTURE_3D, 
        GL_TEXTURE_MIN_FILTER, 
        filterModeToGLint_.at(mode)
    );
    minFilterMode_ = mode;
    glBindTexture(GL_TEXTURE_3D, 0);
}

void OpenGLTextureBuffer3D::bind(uint32_t unit)
{
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_3D, id_);
    textureUnit_ = unit;
}

void OpenGLTextureBuffer3D::bindImage
(
    uint32_t unit, 
    uint32_t level, 
    ImageBindMode mode
)
{
    glBindImageTexture
    (
        unit, 
        id_, 
        level, 
        GL_TRUE, // Layered 
        0, 
        OpenGLImageBindMode(mode), 
        OpenGLInternalFormat(internalFormat_)
    );
    imageUnit_ = unit;
}

void OpenGLTextureBuffer3D::unbind()
{
    if (textureUnit_ == -1)
        return;
    glActiveTexture(GL_TEXTURE0+textureUnit_);
    glBindTexture(GL_TEXTURE_3D, 0);
    textureUnit_ = -1;
}

void OpenGLTextureBuffer3D::unbindImage()
{
    if (imageUnit_ == -1)
        return;
    unbindImageUnit(imageUnit_);
    imageUnit_ = -1;
}

#define READ_DATA_3D(id, dataType, glDataType)                              \
    unsigned int size = width_*height_*depth_*nChannels_;                   \
    GLint glFormat = OpenGLFormat(internalFormat_);                         \
    bool resetAlignment = false;                                            \
    if (glFormat != GL_RGBA && glFormat != GL_RGBA_INTEGER)                 \
    {                                                                       \
        glPixelStorei(GL_PACK_ALIGNMENT, 1);                                \
        resetAlignment = true;                                              \
    }                                                                       \
    else                                                                    \
        glPixelStorei(GL_PACK_ALIGNMENT, 4);                                \
    if (allocate)                                                           \
        data = new dataType[size];                                          \
    glBindTexture(GL_TEXTURE_3D, id);                                       \
    glGetTexImage(GL_TEXTURE_3D, 0, glFormat, glDataType, data);            \
    glBindTexture(GL_TEXTURE_3D, 0);                                        \
    if (resetAlignment)                                                     \
        glPixelStorei(GL_PACK_ALIGNMENT, 4);

void OpenGLTextureBuffer3D::readData(unsigned char*& data, bool allocate)
{
    READ_DATA_3D(id_, unsigned char, GL_UNSIGNED_BYTE)
}

void OpenGLTextureBuffer3D::readData(unsigned int*& data, bool allocate)
{
    READ_DATA_3D(id_, unsigned int, GL_UNSIGNED_INT)
}

void OpenGLTextureBuffer3D::readData(float*& data, bool allocate)
{
    READ_DATA_3D(id_, float, GL_FLOAT)
}

void OpenGLTextureBuffer3D::updateMipmap(bool onlyIfRequiredByFilterMode)
{
    if 
    (
        onlyIfRequiredByFilterMode &&
        (
            minFilterMode_ == FilterMode::Nearest ||
            minFilterMode_ == FilterMode::Linear
        )
    )
        return;
    glBindTexture(GL_TEXTURE_3D, id_);
    glGenerateMipmap(GL_TEXTURE_3D);
    glBindTexture(GL_TEXTURE_3D, 0);
}

//----------------------------------------------------------------------------//
// Framebuffer ---------------------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLFramebuffer::OpenGLFramebuffer
(
    uint32_t width, 
    uint32_t height,
    TextureBuffer::InternalFormat internalFormat
)
{
    width_ = width;
    height_ = height;

    // Create framebuffer
    glGenFramebuffers(1, &id_);
    glBindFramebuffer(GL_FRAMEBUFFER, id_);

    // Create color attachment texture
    colorBuffer_ = makeUnique<OpenGLTextureBuffer2D>
    (
        nullptr, 
        width, 
        height, 
        internalFormat
    );
    colorBufferId_ = colorBuffer_->id();
    colorBuffer_->setMinFilterMode(TextureBuffer::FilterMode::Linear);
    glFramebufferTexture2D
    (
        GL_FRAMEBUFFER, 
        GL_COLOR_ATTACHMENT0, 
        GL_TEXTURE_2D, 
        colorBufferId_, 
        0
    );

    // Create depth buffer
    glGenRenderbuffers(1, &depthBufferId_);
    glBindRenderbuffer(GL_RENDERBUFFER, depthBufferId_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
    glFramebufferRenderbuffer
    (
        GL_FRAMEBUFFER, 
        GL_DEPTH_STENCIL_ATTACHMENT, 
        GL_RENDERBUFFER, 
        depthBufferId_
    );

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Framebuffer setup invalid or incomplete");

    // All color attachments to which I can (but don't have to) draw
    //GLenum bufs[3] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, 
    //GL_COLOR_ATTACHMENT2};
    //glDrawBuffers(3, bufs);
    
    GLenum buffers[1] = {GL_COLOR_ATTACHMENT0};
    glDrawBuffers(1, buffers);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Init color attachment mipmaps
    updateColorBufferMipmap();
}

OpenGLFramebuffer::~OpenGLFramebuffer()
{
    if (activeOne_ == this)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        activeOne_ = nullptr;
    }
    glDeleteRenderbuffers(1, &depthBufferId_);
    //delete colorBuffer_;
    glDeleteFramebuffers(1, &id_);
}

void OpenGLFramebuffer::bind()
{
    if (activeOne_ != nullptr)
    {
        if (activeOne_ == this)
            return;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, id_);
    activeOne_ = this;
}

void OpenGLFramebuffer::unbind()
{
    if (activeOne_ == nullptr)
        return;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    activeOne_ = nullptr;
}

void OpenGLFramebuffer::bindColorBuffer(uint32_t unit)
{
    colorBuffer_->bind(unit);
}

void OpenGLFramebuffer::bindColorBufferToImage
(
    uint32_t unit, 
    uint32_t level, 
    TextureBuffer::ImageBindMode mode
)
{
    colorBuffer_->bindImage(unit, level, mode);
}

void OpenGLFramebuffer::unbindColorBuffer()
{
    colorBuffer_->unbind();
}

void OpenGLFramebuffer::unbindColorBufferFromImage()
{
    colorBuffer_->unbindImage();
}

void OpenGLFramebuffer::bindDepthBuffer(uint32_t unit)
{
    (void)unit;
    /*glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D, depthBufferId_);*/
    //glBindRenderbuffer(GL_RENDERBUFFER, depthBufferId_);
}

template <typename DataType>
void OpenGLFramebuffer::readColorBufferData
(
    DataType*& data, 
    bool yFlip, 
    bool allocate, 
    GLint glDataType
)
{
    if (allocate)
        data = new DataType[colorBufferDataSize()];
    bind();
    GLint glFormat = OpenGLFormat(colorBuffer_->internalFormat());
    bool resetAlignment = false;
    if (glFormat != GL_RGBA && glFormat != GL_RGBA_INTEGER)
    {
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        resetAlignment = true;
    }
    else
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels
    (
        0, 
        0, 
        width_, 
        height_, 
        OpenGLFormat(colorBuffer_->internalFormat()), 
        glDataType, 
        data
    );
    if (resetAlignment)
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
    if (yFlip)
        for(uint32_t line = 0; line != height_/2; ++line)
        {
            std::swap_ranges
            (
                &data[0] + colorBuffer_->nChannels() * width_ * line,
                &data[0] + colorBuffer_->nChannels() * width_ * (line+1),
                &data[0] + colorBuffer_->nChannels() * width_ * (height_-line-1)
            );
        }
}

void OpenGLFramebuffer::readColorBufferData
(
    unsigned char*& data, 
    bool yFlip, 
    bool allocate
)
{
    readColorBufferData(data, yFlip, allocate, GL_UNSIGNED_BYTE);
}

void OpenGLFramebuffer::readColorBufferData
(
    unsigned int*& data, 
    bool yFlip, 
    bool allocate
)
{
    readColorBufferData(data, yFlip, allocate, GL_UNSIGNED_INT);
}

void OpenGLFramebuffer::readColorBufferData
(
    float*& data, 
    bool yFlip, 
    bool allocate
)
{
    readColorBufferData(data, yFlip, allocate, GL_FLOAT);
}

void OpenGLFramebuffer::clearColorBuffer(float r, float g, float b, float a)
{
    auto* previouslyActiveFramebuffer = activeOne_;
    bind();
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT);
    if (previouslyActiveFramebuffer != nullptr)
        previouslyActiveFramebuffer->bind();
}

void OpenGLFramebuffer::updateColorBufferMipmap(bool onlyIfRequiredByFilterMode)
{
    colorBuffer_->updateMipmap(onlyIfRequiredByFilterMode);
}

//----------------------------------------------------------------------------//
// Uniform buffer ------------------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLUniformBuffer::OpenGLUniformBuffer(uint32_t size) :
UniformBuffer(size)
{
    glGenBuffers(1, &id_);
    glBindBuffer(GL_UNIFORM_BUFFER, id_);
    glBufferData(GL_UNIFORM_BUFFER, size, NULL, GL_STATIC_DRAW);
}

OpenGLUniformBuffer::~OpenGLUniformBuffer()
{
    glDeleteBuffers(1, &id_);
}

void OpenGLUniformBuffer::bind()
{
    glBindBuffer(GL_UNIFORM_BUFFER, id_);
}

void OpenGLUniformBuffer::unbind()
{
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void OpenGLUniformBuffer::setBindingPoint(uint32_t bindingPoint)
{
    glBindBuffer(GL_UNIFORM_BUFFER, id_);
    glBindBufferBase(GL_UNIFORM_BUFFER, bindingPoint, id_);
}

void OpenGLUniformBuffer::setData
(
    void* data,
    uint32_t size,
    uint32_t offset
)
{
    glBindBuffer(GL_UNIFORM_BUFFER, id_);
    glBufferSubData
    (
        GL_UNIFORM_BUFFER, 
        offset, 
        size == 0 ? size_ : size, 
        data
    );
}

//----------------------------------------------------------------------------//
// Dynamic uniform buffer ----------------------------------------------------//
//----------------------------------------------------------------------------//

uint32_t OpenGLDynamicUniformBuffer::typeSizeOf(const Uniform* uniform) const
{
    // std140 rules
    static std::unordered_map<Uniform::Type, uint32_t> 
        uniformTypeToSize =
        {
            {Uniform::Type::Bool,        4},
            {Uniform::Type::UInt,        4},
            {Uniform::Type::Int,         4},
            {Uniform::Type::Int2,        8},
            {Uniform::Type::Int3,        12},
            {Uniform::Type::Int4,        16},
            {Uniform::Type::Float,       4},
            {Uniform::Type::Float2,      8},
            {Uniform::Type::Float3,      12},
            {Uniform::Type::Float4,      16},
            {Uniform::Type::Mat3,        36},
            {Uniform::Type::Mat4,        64},
            {Uniform::Type::Sampler2D,   0},
            {Uniform::Type::Sampler3D,   0},
            {Uniform::Type::SamplerCube, 0},
            {Uniform::Type::Image2D,     0},
            {Uniform::Type::Image3D,     0},
            {Uniform::Type::ImageCube,   0}
        };

    return uniformTypeToSize.at(uniform->type());
}

uint32_t OpenGLDynamicUniformBuffer::arrayElementSizeOf
(
    const Uniform* uniform
) const
{
    // std140 rules
    static std::unordered_map<Uniform::Type, uint32_t> 
        uniformTypeToArrayElementSize =
        {
            {Uniform::Type::Bool,        16},
            {Uniform::Type::UInt,        16},
            {Uniform::Type::Int,         16},
            {Uniform::Type::Int2,        16},
            {Uniform::Type::Int3,        16},
            {Uniform::Type::Int4,        16},
            {Uniform::Type::Float,       16},
            {Uniform::Type::Float2,      16},
            {Uniform::Type::Float3,      16},
            {Uniform::Type::Float4,      16},
            {Uniform::Type::Mat3,        16},
            {Uniform::Type::Mat4,        16},
            {Uniform::Type::Sampler2D,   0},
            {Uniform::Type::Sampler3D,   0},
            {Uniform::Type::SamplerCube, 0},
            {Uniform::Type::Image2D,     0},
            {Uniform::Type::Image3D,     0},
            {Uniform::Type::ImageCube,   0}
        };

    return uniformTypeToArrayElementSize.at(uniform->type());
}

uint32_t OpenGLDynamicUniformBuffer::alignmentOf(const Uniform* uniform) const
{
    // std140 rules
    static std::unordered_map<Uniform::Type, uint32_t> 
        uniformTypeToAlignment =
        {
            {Uniform::Type::Bool,        4},
            {Uniform::Type::UInt,        4},
            {Uniform::Type::Int,         4},
            {Uniform::Type::Int2,        8},
            {Uniform::Type::Int3,        16},
            {Uniform::Type::Int4,        16},
            {Uniform::Type::Float,       4},
            {Uniform::Type::Float2,      8},
            {Uniform::Type::Float3,      16},
            {Uniform::Type::Float4,      16},
            {Uniform::Type::Mat3,        48},
            {Uniform::Type::Mat4,        64},
            {Uniform::Type::Sampler2D,   1},
            {Uniform::Type::Sampler3D,   1},
            {Uniform::Type::SamplerCube, 1},
            {Uniform::Type::Image2D,     1},
            {Uniform::Type::Image3D,     1},
            {Uniform::Type::ImageCube,   1}
        };
    if (uniform->isValueArray())
        return 16; // Also per std140 rules
    return uniformTypeToAlignment.at(uniform->type());
}

void OpenGLDynamicUniformBuffer::submitData
(
    const void* data,
    uint32_t size,
    uint32_t offset 
)
{
    glBindBuffer(GL_UNIFORM_BUFFER, id_);
    glBufferSubData
    (
        GL_UNIFORM_BUFFER, 
        offset, 
        size, 
        data
    );
}

OpenGLDynamicUniformBuffer::OpenGLDynamicUniformBuffer
(
    uint32_t maxSize, 
    const std::string& name
) :
DynamicUniformBuffer(maxSize, name)
{
    glGenBuffers(1, &id_);
    glBindBuffer(GL_UNIFORM_BUFFER, id_);
    glBufferData(GL_UNIFORM_BUFFER, maxSize, NULL, GL_DYNAMIC_DRAW);
}

OpenGLDynamicUniformBuffer::~OpenGLDynamicUniformBuffer()
{
    glDeleteBuffers(1, &id_);
}

void OpenGLDynamicUniformBuffer::bind()
{
    glBindBuffer(GL_UNIFORM_BUFFER, id_);
}

void OpenGLDynamicUniformBuffer::unbind()
{
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void OpenGLDynamicUniformBuffer::setBindingPoint(uint32_t bindingPoint)
{
    glBindBuffer(GL_UNIFORM_BUFFER, id_);
    glBindBufferBase(GL_UNIFORM_BUFFER, bindingPoint, id_);
    bindingPoint_ = bindingPoint;
}

std::string OpenGLDynamicUniformBuffer::shaderSource
(
    std::string unnamedUniformPrefix
) const
{
    if (uniformWrappers_.empty() || name_.empty() || bindingPoint_ == -1)
        return "";
    static std::unordered_map<Uniform::Type, std::string> 
        uniformTypeToName =
        {
            {Uniform::Type::Bool, "bool"},
            {Uniform::Type::UInt, "uint"},
            {Uniform::Type::Int, "int"},
            {Uniform::Type::Int2, "ivec2"},
            {Uniform::Type::Int3, "ivec3"},
            {Uniform::Type::Int4, "ivec4"},
            {Uniform::Type::Float, "float"},
            {Uniform::Type::Float2, "vec2"},
            {Uniform::Type::Float3, "vec3"},
            {Uniform::Type::Float4, "vec4"},
            {Uniform::Type::Mat3, "mat3"},
            {Uniform::Type::Mat4, "mat4"},
            {Uniform::Type::Sampler2D, "sampler2D"},
            {Uniform::Type::Sampler3D, "sampler3D"},
            {Uniform::Type::SamplerCube, "samplerCube"},
            {Uniform::Type::Image2D, "image2D"},
            {Uniform::Type::Image3D, "image3D"},
            {Uniform::Type::ImageCube, "imageCube"}
        };
    // Without explicit bindings, the block binding is to be assigned once the
    // shader is linked, via Shader::bindUniformBlock
    std::string layout = "std140";
    if (Window::instance()->context()->capabilities().explicitBindings)
        layout += ", binding="+std::to_string(bindingPoint_);
    std::string source = "layout("+layout+") uniform " + name_ + " {\n";
    bool valid = false;
    uint32_t nUnnamed = 0u;
    for (auto i=0; i<(int)uniformWrappers_.size(); i++)
    {
        // Uniforms that take no space in this buffer, i.e., samplers and
        // images (which are declared by a ShaderBindingTable instead),
        // uniforms that do not fit and expired uniforms, are not declared
        auto& u = uniformWrappers_[i]->uniform;
        if (!u.valid() || uniformWrappers_[i]->size == 0)
            continue;
        // Unnamed uniforms are declared under a placeholder name
        bool named = !u->name.empty();
        source += "    "+uniformTypeToName.at(u->type())+" "+
            (
                named ?
                u->name :
                unnamedUniformPrefix+std::to_string(nUnnamed++)
            );
        if (u->isValueArray())
            source += "["+std::to_string(u->valueArraySize())+"]";
        source += ";\n";
        valid = true;
    }
    if (valid)
        source += "};\n";
    return valid ? source : "";
}

//----------------------------------------------------------------------------//
// Shader storage buffer -----------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLShaderStorageBuffer::OpenGLShaderStorageBuffer(uint32_t size) :
ShaderStorageBuffer(size)
{
    glGenBuffers(1, &id_);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, id_);
    //glBufferData(GL_SHADER_STORAGE_BUFFER, size, NULL, GL_DYNAMIC_DRAW);
    glBufferStorage
    (
        GL_SHADER_STORAGE_BUFFER, 
        size,
        NULL,
        GL_MAP_PERSISTENT_BIT | 
        GL_MAP_COHERENT_BIT |
        GL_MAP_WRITE_BIT | 
        GL_MAP_READ_BIT
    );
}

OpenGLShaderStorageBuffer::~OpenGLShaderStorageBuffer()
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, id_);
    glUnmapBuffer(GL_SHADER_STORAGE_BUFFER);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, id_);
    glDeleteBuffers(1, &id_);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

bool OpenGLShaderStorageBuffer::canRunOnDeviceInUse() const
{
    // Requires OpenGL >= 4.3
    return
        (
            Window::instance()->context()->versionMajor() == 4 &&
            Window::instance()->context()->versionMinor() >= 3
        ) ||
        Window::instance()->context()->versionMajor() > 4;
}

void OpenGLShaderStorageBuffer::bind()
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, id_);
}

void OpenGLShaderStorageBuffer::unbind()
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void OpenGLShaderStorageBuffer::setBindingPoint(uint32_t bindingPoint)
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, id_);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, bindingPoint, id_);
}

bool OpenGLShaderStorageBuffer::isBoundToBindingPoint
(
    uint32_t bindingPoint
) const
{
    GLint boundBuffer = 0;
    glGetIntegeri_v(GL_SHADER_STORAGE_BUFFER_BINDING, bindingPoint, &boundBuffer);
    return boundBuffer == (GLint)id_;
}

void* OpenGLShaderStorageBuffer::mapData
(
    uint32_t size,
    uint32_t offset
)
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, id_);
    glUnmapBuffer(GL_SHADER_STORAGE_BUFFER);
    return glMapBufferRange
    (
        GL_SHADER_STORAGE_BUFFER, 
        offset, 
        size == 0 ? size_ : size,
        GL_MAP_PERSISTENT_BIT | 
        GL_MAP_COHERENT_BIT |
        GL_MAP_WRITE_BIT | 
        GL_MAP_READ_BIT
    );
}

// Wait for all shader invocations writing to this SSBO to finish writing
void OpenGLShaderStorageBuffer::memoryBarrier()
{
    glMemoryBarrier
    (
        GL_BUFFER_UPDATE_BARRIER_BIT | 
        GL_SHADER_STORAGE_BARRIER_BIT |
        GL_CLIENT_MAPPED_BUFFER_BARRIER_BIT |
        GL_TEXTURE_FETCH_BARRIER_BIT |
        GL_SHADER_IMAGE_ACCESS_BARRIER_BIT
    );
}

void OpenGLShaderStorageBuffer::fenceSync()
{
    OpenGLWaitSync();
}

//----------------------------------------------------------------------------//
// Vertex buffer -------------------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLVertexBuffer::OpenGLVertexBuffer(float* vertices, uint32_t size)
{
    count_ = size/((uint32_t)sizeof(float));
    glGenBuffers(1, &id_);
    glBindBuffer(GL_ARRAY_BUFFER, id_);
    glBufferData(GL_ARRAY_BUFFER, size, vertices, GL_STATIC_DRAW);
}

OpenGLVertexBuffer::~OpenGLVertexBuffer()
{
    // On a copy, as unbindVertexBuffer erases from vertexArrays_
    auto vertexArrays = vertexArrays_;
    for (VertexArray* va : vertexArrays)
    {
        va->unbindVertexBuffer(this);
    }
    glDeleteBuffers(1, &id_);
}

void OpenGLVertexBuffer::bind()
{
    glBindBuffer(GL_ARRAY_BUFFER, id_);
    VertexBuffer::setLayout();
}

void OpenGLVertexBuffer::unbind()
{
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void OpenGLVertexBuffer::setLayout
(
    const VertexBufferLayout& layout
)
{
    auto GLType = [](const VertexBufferLayout::Element& e)
    {
        switch(e.attribute.type)
        {
            case (VertexBufferLayout::Attribute::Type::Bool) :
                return GL_BOOL;
            case (VertexBufferLayout::Attribute::Type::UInt) :
                return GL_UNSIGNED_BYTE;
            case (VertexBufferLayout::Attribute::Type::Int) :
            case (VertexBufferLayout::Attribute::Type::Int2) :
            case (VertexBufferLayout::Attribute::Type::Int3) :
            case (VertexBufferLayout::Attribute::Type::Int4) :
                return GL_INT;
            case (VertexBufferLayout::Attribute::Type::Float) :
            case (VertexBufferLayout::Attribute::Type::Float2) :
            case (VertexBufferLayout::Attribute::Type::Float3) :
            case (VertexBufferLayout::Attribute::Type::Float4) :
            case (VertexBufferLayout::Attribute::Type::Mat3) :
            case (VertexBufferLayout::Attribute::Type::Mat4) :
                return GL_FLOAT;
        }
        return GL_FLOAT;
    };

    uint32_t stride(layout.stride());
    for(const VertexBufferLayout::Element& e : layout.elements())
    {
        glVertexAttribPointer
        (   
            e.location, 
            e.attribute.nCmpts, 
            GLType(e), 
            e.normalized? GL_TRUE : GL_FALSE, 
            stride, 
            (void*)(intptr_t)e.offset
        );
        glEnableVertexAttribArray(e.location);
    }
}

void OpenGLVertexBuffer::updateVertices(float* vertices, uint32_t size)
{
    glBindBuffer(GL_ARRAY_BUFFER, id_);
    glBufferSubData(GL_ARRAY_BUFFER, 0, size, vertices);
}

//----------------------------------------------------------------------------//
// Index buffer --------------------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLIndexBuffer::OpenGLIndexBuffer(uint32_t* indices, uint32_t size)
{
    count_ = size/((uint32_t)sizeof(uint32_t));
    glGenBuffers(1, &id_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, size, indices, GL_STATIC_DRAW);
}

OpenGLIndexBuffer::~OpenGLIndexBuffer()
{
    // On a copy, as unbindIndexBuffer erases from vertexArrays_
    auto vertexArrays = vertexArrays_;
    for (VertexArray* va : vertexArrays)
    {
        va->unbindIndexBuffer();
    }
    glDeleteBuffers(1, &id_);
}

void OpenGLIndexBuffer::bind() 
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id_);
}

void OpenGLIndexBuffer::unbind() 
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void OpenGLIndexBuffer::updateIndices(uint32_t* indices, uint32_t size)
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id_);
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, size, indices);
}

//----------------------------------------------------------------------------//
// Vertex array --------------------------------------------------------------//
//----------------------------------------------------------------------------//

OpenGLVertexArray::OpenGLVertexArray()
{
    glBindVertexArray(0);
    activeOne_ = nullptr; // As no vertex array is bound now
    glGenVertexArrays(1, &id_);
}

OpenGLVertexArray::~OpenGLVertexArray()
{
    // On a copy, as unbindVertexBuffer erases from vertexBuffers_
    auto vertexBuffers = vertexBuffers_;
    for (auto* v : vertexBuffers)
    {
        unbindVertexBuffer(v);
    }
    unbindIndexBuffer();
    // Both unbind calls above bind this vertex array. Unless reset, a vertex
    // array later created at the same address would be taken as already
    // bound, and bind() would then never actually bind it
    if (activeOne_ == this)
    {
        glBindVertexArray(0);
        activeOne_ = nullptr;
    }
    glDeleteVertexArrays(1, &id_);
}

void OpenGLVertexArray::bind()
{
    if (activeOne_ != nullptr)
    {
        if (activeOne_ == this)
            return;
    }
    glBindVertexArray(id_);
    activeOne_ = this;
}

void OpenGLVertexArray::unbind()
{
    if (activeOne_ == nullptr)
        return;
    glBindVertexArray(0);
    activeOne_ = nullptr;
}

void OpenGLVertexArray::bindVertexBuffer(VertexBuffer* vertexBuffer)
{
    // When bidning a vertex buffer to this vertex array, first check if the 
    // buffer was already registered. If not, register it and also register the
    // array with the buffer
    auto it = Helpers::findInPtrVector(vertexBuffer, vertexBuffers_);
    if (it != vertexBuffers_.end()) // If found
        return;
    vertexBuffers_.push_back(vertexBuffer);
    vertexBuffer->vertexArrays().push_back(this);
    
    bind();
    vertexBuffer->bind();
}

void OpenGLVertexArray::unbindVertexBuffer(VertexBuffer* vertexBuffer)
{
    // When unregistering a vertex buffer from this array, first check if the
    // buffer was already registered. If so, unregister it, and also unregister
    // the array with the buffer
    auto it = Helpers::findInPtrVector(vertexBuffer, vertexBuffers_);
    if (it == vertexBuffers_.end()) // If not found
        return;
    vertexBuffers_.erase(it);
    auto it2 = Helpers::findInPtrVector<VertexArray>
    (
        this, vertexBuffer->vertexArrays()
    );
    if (it2 != vertexBuffer->vertexArrays().end()) // If found
        vertexBuffer->vertexArrays().erase(it2);
    
    bind();
    vertexBuffer->unbind();
}

void OpenGLVertexArray::bindIndexBuffer(IndexBuffer* indexBuffer)
{
    if (indexBuffer == nullptr)
        return;
    indexBuffer->vertexArrays().push_back(this);
    bind();
    indexBuffer->bind();
    indexBuffer_ = indexBuffer;
}

void OpenGLVertexArray::unbindIndexBuffer()
{
    if (indexBuffer_ == nullptr)
        return;
    auto it = Helpers::findInPtrVector<VertexArray>
    (
        this, indexBuffer_->vertexArrays()
    );
    if (it != indexBuffer_->vertexArrays().end()) // If found
        indexBuffer_->vertexArrays().erase(it);
    bind();
    indexBuffer_->unbind();
    indexBuffer_ = nullptr;
}

}