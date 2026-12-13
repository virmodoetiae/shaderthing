#ifndef V_BUFFERS_H
#define V_BUFFERS_H

#include <vector>
#include <unordered_map>
#include <iostream>
#include "vir/include/vpointers.h"
#include "vir/include/vgraphics/vcore/vuniform.h"

namespace vir
{

//----------------------------------------------------------------------------//

class TextureBuffer 
{
public:
    // Format of a single element stored in the texture on the device (GPU)
    // side. The number of letters before the first underscore is the number of
    // channels. The letters after the second underscore mean:
    // - UNI, unsigned normalized integer, [0-255] but treated as [0.0-1.0]
    // - UI, unsigned integer
    // - SF, signed float
    // The last number is the bit depth of each component.
    // The AUTO_* formats are requests only, for the create functions that read
    // file data (no texture ever has one): the number of channels is the
    // file's own, the components are those in the name (AUTO_NO_RGB: the
    // file's own too, as Undefined gets them). The _NO_RGB variants turn RGB
    // into RGBA. See resolveFormat
    enum class InternalFormat
    {
        Undefined = 0,
        R_UNI_8 = 1,
        R_UI_8 = 2,
        R_UI_32 = 13,
        R_SF_32 = 10,
        RG_UNI_8 = 3,
        RG_UI_8 = 4,
        RG_UI_32 = 14,
        RG_SF_32 = 11,
        RGB_UNI_8 = 5,
        RGB_UI_8 = 6,
        RGB_UI_32 = 15,
        RGB_SF_32 = 12,
        RGBA_UNI_8 = 7,
        RGBA_UI_8 = 8,
        RGBA_UI_32 = 16,
        RGBA_SF_32 = 9,
        AUTO_UNI_8 = 100,
        AUTO_UI_8 = 101,
        AUTO_UI_32 = 102,
        AUTO_SF_32 = 103,
        AUTO_UNI_8_NO_RGB = 104,
        AUTO_UI_8_NO_RGB = 105,
        AUTO_UI_32_NO_RGB = 106,
        AUTO_SF_32_NO_RGB = 107,
        AUTO_NO_RGB = 108
    };
    enum class DataType
    {
        UnsignedChar,
        UnsignedInt,
        Float
    };
    enum class WrapMode
    {
        ClampToBorder = 0,
        ClampToEdge = 1,
        Repeat = 2,
        MirroredRepeat = 3
    };
    enum class FilterMode
    {
        Nearest = 0,
        Linear = 1,
        NearestMipmapNearest = 2,
        LinearMipmapNearest = 3,
        NearestMipmapLinear = 4,
        LinearMipmapLinear = 5
    };
    enum class ImageBindMode
    {
        ReadOnly = 0,
        WriteOnly = 1,
        ReadWrite = 2
    };
    static const std::unordered_map<InternalFormat, std::string> 
        internalFormatToName;
    static const std::unordered_map<InternalFormat, std::string>
        internalFormatToShortName;
    static const std::unordered_map<InternalFormat, bool> 
        internalFormatToIsUnsigned;
    static const std::unordered_map<InternalFormat, DataType> 
        internalFormatToDataType;
    static const std::unordered_map<InternalFormat, uint32_t> 
        internalFormatToBytes;
    static const std::unordered_map<WrapMode, std::string> wrapModeToName;
    static const std::unordered_map<FilterMode, std::string> filterModeToName;
protected:
    uint32_t id_;
    uint32_t nDimensions_;
    uint32_t nChannels_;
    InternalFormat internalFormat_;
    WrapMode wrapModes_[3];
    FilterMode magFilterMode_;
    FilterMode minFilterMode_;
    // Texture unit this texture was last bound to by bind, -1 if none or if
    // since unbound by unbind
    int textureUnit_ = -1;
    // Image unit this texture was last bound to by bindImage, -1 if none or
    // if since unbound by unbindImage
    int imageUnit_ = -1;
    TextureBuffer(InternalFormat internalFormat=InternalFormat::Undefined):
    id_(0),
    nDimensions_(0),
    nChannels_(nChannels(internalFormat)),
    internalFormat_(internalFormat)
    {
        for (int i=0; i<3; i++) 
            wrapModes_[i] = WrapMode::ClampToBorder;
        magFilterMode_ = FilterMode::Nearest;
        minFilterMode_ = FilterMode::LinearMipmapLinear;
    }
public:
    virtual ~TextureBuffer(){}
    uint32_t id() const {return id_;}
    uint32_t nChannels() const {return nChannels_;}
    InternalFormat internalFormat() const {return internalFormat_;}
    WrapMode wrapMode(uint32_t index) const {return wrapModes_[index];}
    FilterMode magFilterMode() const {return magFilterMode_;}
    FilterMode minFilterMode() const {return minFilterMode_;}
    DataType dataType() const 
    {
        return internalFormatToDataType.at(internalFormat_);
    }
    bool isInternalFormatUnsigned() const 
    {
        return internalFormatToIsUnsigned.at(internalFormat_);
    }
    virtual void bind(uint32_t  unit) = 0;
    virtual void bindImage(uint32_t unit, uint32_t level, ImageBindMode mode)=0;
    // Leaves no texture bound at the texture unit this texture was last bound
    // to by bind, if any (for the texture target of this texture)
    virtual void unbind() = 0;
    // Leaves no image bound at the image unit this texture was last bound to
    // by bindImage, if any
    virtual void unbindImage() = 0;
    virtual void setWrapMode
    (
        uint32_t index,
        WrapMode value
    ) = 0;
    virtual void setMagFilterMode(FilterMode mode) = 0;
    virtual void setMinFilterMode(FilterMode mode) = 0;
    virtual void updateMipmap(bool onlyIfRequiredByFilterMode=true) = 0;
    // Maximum GPU memory that can be occupied by this texture buffer (in bytes)
    virtual uint64_t maxMemoryFootprint() const = 0;
    bool operator==(const TextureBuffer& rhs) const
    {
        return id_ == rhs.id();
    }
    static uint32_t nChannels(InternalFormat internalFormat)
    {
        switch (internalFormat)
        {
            case InternalFormat::Undefined :
                return 0;
            case InternalFormat::R_UNI_8 :
            case InternalFormat::R_UI_8 :
            case InternalFormat::R_UI_32 :
            case InternalFormat::R_SF_32 :
                return 1;
            case InternalFormat::RG_UNI_8 :
            case InternalFormat::RG_UI_8 :
            case InternalFormat::RG_UI_32 :
            case InternalFormat::RG_SF_32 :
                return 2;
            case InternalFormat::RGB_UNI_8 :
            case InternalFormat::RGB_UI_8 :
            case InternalFormat::RGB_UI_32 :
            case InternalFormat::RGB_SF_32 :
                return 3;
            case InternalFormat::RGBA_UNI_8 :
            case InternalFormat::RGBA_UI_8 :
            case InternalFormat::RGBA_UI_32 :
            case InternalFormat::RGBA_SF_32 :
                return 4;
            // Unknown until the file data is read
            case InternalFormat::AUTO_UNI_8 :
            case InternalFormat::AUTO_UI_8 :
            case InternalFormat::AUTO_UI_32 :
            case InternalFormat::AUTO_SF_32 :
            case InternalFormat::AUTO_UNI_8_NO_RGB :
            case InternalFormat::AUTO_UI_8_NO_RGB :
            case InternalFormat::AUTO_UI_32_NO_RGB :
            case InternalFormat::AUTO_SF_32_NO_RGB :
            case InternalFormat::AUTO_NO_RGB :
                return 0;
        }
        return 0;
    }
    // True for the AUTO_* (request-only) formats
    static bool isAuto(InternalFormat internalFormat)
    {
        return internalFormat >= InternalFormat::AUTO_UNI_8 &&
               internalFormat <= InternalFormat::AUTO_NO_RGB;
    }
    // The internal format to give the data of a file whose own format is
    // fileFormat (the format Undefined gets for it), when internalFormat is
    // requested: fileFormat for Undefined, its AUTO_* counterpart for an
    // AUTO_* format, internalFormat itself otherwise. Undefined if fileFormat
    // is Undefined and internalFormat is Undefined or AUTO_*
    static InternalFormat resolveFormat
    (
        InternalFormat internalFormat,
        InternalFormat fileFormat
    );
    static InternalFormat defaultInternalFormat(uint32_t nChannels)
    {
        switch (nChannels)
        {
            case 1 :
                return InternalFormat::R_UNI_8;
            case 2 :
                return InternalFormat::RG_UNI_8;
            case 3 : 
                return InternalFormat::RGB_UNI_8;
            case 4 :
                return InternalFormat::RGBA_UNI_8;
        }
        return InternalFormat::Undefined;
    }
};

//----------------------------------------------------------------------------//

class TextureBuffer2D : public TextureBuffer
{
protected:
    uint32_t width_  = 0;
    uint32_t height_ = 0;
    
    TextureBuffer2D(){nDimensions_=2;}
    TextureBuffer2D
    (
        const unsigned char* data, 
        uint32_t width,
        uint32_t height,
        InternalFormat internalFormat
    ):TextureBuffer(internalFormat),width_(width),height_(height)
    {
        nDimensions_=2;
    }
public:
    virtual ~TextureBuffer2D(){}
    static UniquePtr<TextureBuffer2D> create
    (
        const unsigned char* data, 
        uint32_t width,
        uint32_t height,
        InternalFormat internalFormat
    );
    // Create a texture object starting from file data loaded from an image file,
    // e.g., .png, .jpg, .jpeg, .hdr, .ktx2, etc. The appropriate format will be
    // deduced when possibile if internalFormat == InternalFormat::Undefined,
    // partially deduced if it is an AUTO_* format (see InternalFormat),
    // otherwise the data will be converted to it. A nullptr is returned if the
    // creation fails
    static UniquePtr<TextureBuffer2D> create
    (
        const unsigned char* fileData,
        uint32_t size,
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    // Create a texture object starting from an image file on disk, same as
    // above
    static UniquePtr<TextureBuffer2D> create
    (
        std::string filepath, 
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    // Retrieve the texture data as unsigned char, and store it in the provided
    // array. If allocate is true, the array will be re-allocated with the 
    // correct size and data type
    virtual void readData(unsigned char*& data, bool allocate=false) = 0;
    // Retrieve the texture data as unsigned int, and store it in the provided
    // array. If allocate is true, the array will be re-allocated with the 
    // correct size and data type
    virtual void readData(unsigned int*& data, bool allocate=false) = 0;
    // Retrieve the texture data as float, and store it in the provided
    // array. If allocate is true, the array will be re-allocated with the 
    // correct size and data type
    virtual void readData(float*& data, bool allocate=false) = 0;
    uint32_t width() const {return width_;}
    uint32_t height() const {return height_;}
    uint64_t maxMemoryFootprint() const override;
};

//----------------------------------------------------------------------------//

class AnimatedTextureBuffer2D : public TextureBuffer2D
{
protected:
    // Current animation time
    float time_;
    // Current frame counter
    uint32_t frameIndex_;
    // Current frame
    TextureBuffer2D* frame_;
    // Frames stored as individual TextureBuffer2Ds
    std::vector<TextureBuffer2D*> frames_;
    // True if the TextureBuffer2Ds in frames_ are owned by this object. If 
    // such, they are deleted alongside this object
    bool isFrameOwner_;
    // Duration of a frame in time
    float frameDuration_;
    // Default constructor
    AnimatedTextureBuffer2D();
    // Construct from raw data and frame parameters
    AnimatedTextureBuffer2D
    (
        const unsigned char* data, 
        uint32_t width,
        uint32_t height,
        uint32_t nFrames,
        InternalFormat internalFormat
    );
    // Construct from existing TextureBuffer2Ds
    AnimatedTextureBuffer2D
    (
        std::vector<TextureBuffer2D*>& frames,
        bool gainFrameOwnership = false
    );
public:
    virtual ~AnimatedTextureBuffer2D();
    static UniquePtr<AnimatedTextureBuffer2D> create // From raw data
    (
        const unsigned char* data, 
        uint32_t width,
        uint32_t height,
        uint32_t nFrames,
        InternalFormat internalFormat
    );
    static UniquePtr<AnimatedTextureBuffer2D> create // From file data
    (
        const unsigned char* fileData, 
        uint32_t size,
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    static UniquePtr<AnimatedTextureBuffer2D> create // From file (GIF image)
    (
        std::string filepath, 
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    static UniquePtr<AnimatedTextureBuffer2D> create // From existing TextureBuffer2Ds
    (
        std::vector<TextureBuffer2D*>& frames,
        bool gainFrameOwnership = false
    );
    uint64_t maxMemoryFootprint() const override;
    // Current animation time
    float time() const {return time_;}
    // Number of frames
    uint32_t nFrames() const {return frames_.size();}
    // Current animation frame
    TextureBuffer2D* frame() {return frame_;}
    // Advances the current frame index by 1 and returns the frame
    TextureBuffer2D* nextFrame();
    // Reduceds the current frame index by 1 and returns the frame
    TextureBuffer2D* previousFrame();
    // Current frame native texture ID
    int frameId() const;
    // Current frame index in [0, nFrames-1]
    uint32_t frameIndex() const {return frameIndex_;}
    // Frame duration in time
    float frameDuration() const {return frameDuration_;}
    // Overall animation duration
    float duration() const {return frames_.size()*frameDuration_;}
    // Frames per second
    float fps() const {return (frameDuration_ == 0) ? 0. : 1.f/frameDuration_;}
    // Set current animation frame, frameIndex, time, from a given desired
    // frameIndex. If index >= nFrames, it is modulo'd
    void setFrameIndex(uint32_t index);
    // Set current animation frame, frameIndex, time, from a given desired
    // time. If time >= duration, it is modulo'd
    void setTime(float time);
    // Set animation duration
    void setFrameDuration(float dt);
    // Set animation fps
    void setFps(float fps);
    // Set overall animation duration
    void setDuration(float t);
    // Increase the animation time by dt, which might or might not advance the
    // animation frame
    void advanceTime(float dt);
};

//----------------------------------------------------------------------------//

class CubeMapBuffer : public TextureBuffer2D
{
protected:
    CubeMapBuffer(){}
    CubeMapBuffer
    (
        const unsigned char* faceData[6], 
        uint32_t width,
        uint32_t height,
        InternalFormat internalFormat
    ):TextureBuffer2D(nullptr, width, height, internalFormat){}
public:
    virtual ~CubeMapBuffer(){}
    // Faces are always in the order +X, -X, +Y, -Y, +Z, -Z (as in
    // GL_TEXTURE_CUBE_MAP_POSITIVE_X + i), each starting from its top row.
    // readData returns all six faces, one after the other.
    // In all create functions, the internal format of the file data is used
    // if internalFormat == InternalFormat::Undefined, resolved from it if
    // internalFormat is an AUTO_* format (see InternalFormat), otherwise the
    // data is converted to internalFormat. A nullptr is returned if the
    // creation fails
 
    // Create a cube map from a KTX2 file on disk holding a whole cube map
    // (all six faces). Any other file is rejected
    static UniquePtr<CubeMapBuffer> create
    (
        std::string filepath,
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    // Same, from the data of such a file
    static UniquePtr<CubeMapBuffer> create
    (
        const unsigned char* fileData,
        uint32_t size,
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    // Create a cube map from six image files on disk, one per face. Each can
    // be a KTX2 file of a 2D texture or an image stb_image reads (.png, .jpg,
    // etc.), shown as it would be in an image viewer. The faces must be
    // square and of the same size. Without a requested internalFormat, the
    // first face sets it and the others are converted to it; .png/.jpg faces
    // cannot be converted to 32-bit formats
    static UniquePtr<CubeMapBuffer> create
    (
        std::string filepaths[6],
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    // Same, from the data of six such files
    static UniquePtr<CubeMapBuffer> create
    (
        const unsigned char* fileData[6],
        uint32_t size[6],
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    // Create a cube map from raw texel data, one pointer per face
    static UniquePtr<CubeMapBuffer> create
    (
        const unsigned char* faceData[6],
        uint32_t width,
        uint32_t height,
        InternalFormat internalFormat
    );
    static bool validFace(const TextureBuffer2D* face);
    static bool validFaces(const TextureBuffer2D* faces[6]);
    uint64_t maxMemoryFootprint() const override;
};

//----------------------------------------------------------------------------//

class TextureBuffer3D : public TextureBuffer
{
protected:
    uint32_t width_  = 0;
    uint32_t height_ = 0;
    uint32_t depth_ = 0;
    
    TextureBuffer3D(){nDimensions_=2;}
    TextureBuffer3D
    (
        const unsigned char* data, 
        uint32_t width,
        uint32_t height,
        uint32_t depth,
        InternalFormat internalFormat
    ):TextureBuffer(internalFormat),width_(width),height_(height),depth_(depth)
    {
        nDimensions_=3;
    }
public:
    virtual ~TextureBuffer3D(){}
    static uint32_t maxSideSize();
    static UniquePtr<TextureBuffer3D> create
    (
        const unsigned char* data, 
        uint32_t width,
        uint32_t height,
        uint32_t depth,
        InternalFormat internalFormat
    );
    // Create a texture object starting from file data loaded from an image file,
    // currently only ktx2 files. A nullptr is returned if the creation fails
    static UniquePtr<TextureBuffer3D> create
    (
        const unsigned char* fileData, 
        uint32_t size,
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    // Create a texture object starting from a ktx2 filepath on disk
    static UniquePtr<TextureBuffer3D> create
    (
        std::string filepath, 
        InternalFormat internalFormat = InternalFormat::Undefined
    );
    // Retrieve the texture data as unsigned char, and store it in the provided
    // array. If allocate is true, the array will be re-allocated with the 
    // correct size and data type
    virtual void readData(unsigned char*& data, bool allocate=false) = 0;
    // Retrieve the texture data as unsigned int, and store it in the provided
    // array. If allocate is true, the array will be re-allocated with the 
    // correct size and data type
    virtual void readData(unsigned int*& data, bool allocate=false) = 0;
    // Retrieve the texture data as float, and store it in the provided
    // array. If allocate is true, the array will be re-allocated with the 
    // correct size and data type
    virtual void readData(float*& data, bool allocate=false) = 0;
    uint32_t width() const {return width_;}
    uint32_t height() const {return height_;}
    uint32_t depth() const {return depth_;}
    uint64_t maxMemoryFootprint() const override;
};

//----------------------------------------------------------------------------//

class Framebuffer
{
protected:
    //
    static Framebuffer* activeOne_; // Could transition to WeakPtr
    uint32_t id_;
    uint32_t colorBufferId_;
    uint32_t depthBufferId_;
    uint32_t width_;
    uint32_t height_;
    UniquePtr<TextureBuffer2D> colorBuffer_;
    Framebuffer():id_(0){};
public:
    virtual ~Framebuffer(){}
    static UniquePtr<Framebuffer> create
    (
        uint32_t width, 
        uint32_t height, 
        TextureBuffer::InternalFormat format = 
            TextureBuffer::InternalFormat::RGBA_UNI_8
    );
    static Framebuffer*& activeOne(){return activeOne_;}
    virtual void bind() = 0;
    virtual void unbind() = 0;
    virtual void bindColorBuffer(uint32_t unit) = 0;
    virtual void bindColorBufferToImage
    (
        uint32_t unit, 
        uint32_t level, 
        TextureBuffer::ImageBindMode bindMode
    ) = 0;
    virtual void bindDepthBuffer(uint32_t) = 0;
    virtual void unbindColorBuffer() = 0;
    virtual void unbindColorBufferFromImage() = 0;
    virtual void readColorBufferData(unsigned char*& data, bool yFlip=false, bool allocate=false) = 0;
    virtual void readColorBufferData(unsigned int*& data, bool yFlip=false, bool allocate=false) = 0;
    virtual void readColorBufferData(float*& data, bool yFlip=false, bool allocate=false) = 0;
    virtual void clearColorBuffer(float r=0,float g=0,float b=0,float a=0) = 0;
    virtual void updateColorBufferMipmap(bool onlyIfRequiredByFilterMode=true) = 0;
    uint32_t id() const {return id_;}
    uint32_t colorBufferId() const {return colorBufferId_;}
    uint32_t width() const {return width_;}
    uint32_t height() const {return height_;}
    uint32_t colorBufferNChannels() const {return colorBuffer_->nChannels();}
    uint32_t colorBufferDataSize() const {return width_*height_*colorBuffer_->nChannels();}
    TextureBuffer::InternalFormat colorBufferInternalFormat() const
    {
        return colorBuffer_->internalFormat();
    }
    TextureBuffer::WrapMode colorBufferWrapMode(uint32_t index) const
    {
        if (colorBuffer_ == nullptr)
            return TextureBuffer::WrapMode::ClampToBorder;
        return colorBuffer_->wrapMode(index);
    }
    TextureBuffer::FilterMode colorBufferMagFilterMode() const
    {
        if (colorBuffer_ == nullptr)
            return TextureBuffer::FilterMode::Nearest;
        return colorBuffer_->magFilterMode();
    }
    TextureBuffer::FilterMode colorBufferMinFilterMode() const
    {
        if (colorBuffer_ == nullptr)
            return TextureBuffer::FilterMode::Nearest;
        return colorBuffer_->minFilterMode();
    }
    TextureBuffer::DataType colorBufferDataType() const
    {
        if (colorBuffer_ == nullptr)
            return TextureBuffer::DataType::UnsignedChar;
        return colorBuffer_->dataType();
    }
    void setColorBufferWrapMode(uint32_t index, TextureBuffer::WrapMode mode)
    {
        if (colorBuffer_ == nullptr)
            return;
        colorBuffer_->setWrapMode(index, mode);
    }
    void setColorBufferMagFilterMode(TextureBuffer::FilterMode mode)
    {
        if (colorBuffer_ == nullptr)
            return;
        colorBuffer_->setMagFilterMode(mode);
    }
    void setColorBufferMinFilterMode(TextureBuffer::FilterMode mode)
    {
        if (colorBuffer_ == nullptr)
            return;
        colorBuffer_->setMinFilterMode(mode);
    }
    bool operator==(const TextureBuffer& rhs) const
    {
        return id_ == rhs.id();
    }
};

//----------------------------------------------------------------------------//

class UniformBuffer
{
protected :
    uint32_t id_;
    uint32_t size_;
    UniformBuffer(uint32_t size=0):id_(0), size_(size){};
public :
    virtual ~UniformBuffer(){}
    static UniquePtr<UniformBuffer> create(uint32_t size);
    uint32_t id() const {return id_;}
    virtual void bind() = 0;
    virtual void unbind() = 0;
    virtual void setBindingPoint(uint32_t) = 0;
    virtual void setData
    (
        void* data,
        uint32_t size = 0,
        uint32_t offset = 0
    ) = 0;
};

//----------------------------------------------------------------------------//

class DynamicUniformBuffer : public EnableWeakFromThis<DynamicUniformBuffer>
{
protected :

    struct UniformWrapper
    {
        WeakPtr<Uniform> uniform;
        uint32_t size = 0u;
        uint32_t typeSize = 0u;
        uint32_t offset = 0u;
        uint32_t arrayElementSize = 0u;
        uint32_t arraySubmissionIndexStart = 0u;
        uint32_t arraySubmissionIndexEnd = 0u;
        UniformWrapper* previous = nullptr;
        UniformWrapper* next = nullptr;
        bool markedForSubmission = false;
        bool markedForDeletion = false;
        // False if the uniform does not fit within maxSize_, in which case it
        // takes no space in the buffer (see recalculateUniformSizesAndOffsets)
        bool fits = true;
        bool isUniformArray() const {return uniform->isValueArray();}
        bool operator==(const UniformWrapper& other) const 
        {
            return uniform == other.uniform;
        }
    };

    uint32_t id_;
    uint32_t size_;
    uint32_t maxSize_;
    int bindingPoint_;
    std::string name_;
    uint32_t nUniformsMarkedForSubmission_ = 0u;
    std::vector<UniformWrapper*> uniformWrappers_ = {};
    std::unordered_map<const Uniform*, UniformWrapper*> 
        uniformWrappersMap_ = {};
    unsigned char* rawBuffer_ = nullptr;

    DynamicUniformBuffer(uint32_t maxSize, const std::string& name);

    uint32_t sizeOf(const Uniform* uniform) const;

    virtual uint32_t typeSizeOf(const Uniform* uniform) const = 0;
    virtual uint32_t arrayElementSizeOf(const Uniform* uniform) const = 0;
    virtual uint32_t alignmentOf(const Uniform* uniform) const = 0;
    virtual void submitData
    (
        const void* data,
        uint32_t size,
        uint32_t offset = 0
    ) = 0;
    
    bool markUniformForSubmission
    (
        const Uniform* uniform,
        uint32_t indexStart,
        uint32_t indexEnd
    );
    bool submitUniform
    (
        const Uniform* uniform,
        uint32_t arrayIndexStart,
        uint32_t arrayIndexEnd
    );
    bool submitArrayUniformRangeNoCheck
    (
        UniformWrapper* uw,
        uint32_t arrayIndexStart,
        uint32_t arrayIndexEnd
    );

public :

    virtual ~DynamicUniformBuffer();

    static UniquePtr<DynamicUniformBuffer> create
    (
        uint32_t size, 
        const std::string& name
    );
    
    uint32_t id() const {return id_;}
    const std::string& name() const {return name_;}
    // Size of the data of all uniforms in this buffer that fit in it
    uint32_t size() const {return size_;}
    uint32_t maxSize() const {return maxSize_;}

    // Adds a uniform to this buffer, unless it is not valid or already in
    // this buffer, in which case false is returned. A uniform of a type with
    // no data (i.e., a sampler or an image) takes no space in this buffer,
    // and neither does one that does not fit in it, see fits
    bool addUniform(WeakPtr<Uniform> uniform);
    bool addUniform(const UniquePtr<Uniform>& uniform) 
    {
        return addUniform(uniform.getWeak());
    };
    bool addUniform(UniquePtr<Uniform>&& uniform) 
    {
        return addUniform(uniform.getWeak());
    };
    bool removeUniform(WeakPtr<Uniform> uniform);
    bool removeUniform(const UniquePtr<Uniform>& uniform)
    {
        return removeUniform(uniform.getWeak());
    }
    
    // To be called if the type of a uniform in this wrapper has changed
    void recalculateUniformSizesAndOffsets();
    // True if the uniform is in this buffer and fits within its maximum size.
    // A uniform that does not fit, e.g., because it was added to a full
    // buffer, or because the uniforms before it in this buffer grew in size,
    // stays in this buffer but takes no space in it: it is neither declared
    // in shaderSource nor submitted, until enough space is freed for it
    bool fits(const Uniform* uniform) const;
    // Marks a uniform for submission to the GPU on the next invokation of 
    // submitUniforms(false). If the uniform is an array, the entire array range
    // will be marked for submission
    bool markUniformForSubmission(const Uniform* uniform);
    // Marks a given range of an array uniform for submission. If the range end
    // is omitted, a single element of the array uniform will be marked for
    // submission
    bool markArrayUniformRangeForSubmission
    (
        const Uniform* uniform,
        uint32_t arrayIndexStart,
        uint32_t arrayIndexEnd = 0u
    );
    // Marks all uniforms between uniform0 and uniform1 (both included) for
    // submission. If uniform0 is not found, the submission range will start
    // from the first uniform in the block. If uniform1 is not found, the 
    // submission range will end at the last uniform in the block
    bool markContiguousUniformsForSubmission
    (
        const Uniform* uniform0, 
        const Uniform* uniform1
    );
    // Submit the data of a single uniform to the GPU, regardless of whether it
    // has been marked for submission or not. If the uniform is an array, the
    // entire array will be submitted
    bool submitUniform
    (
        const Uniform* uniform
    );
    // Submit a given range of an array uniform to the GPU. If the range end
    // is omitted, a single element of the array uniform will be submitted
    bool submitArrayUniformRange
    (
        const Uniform* uniform,
        uint32_t arrayIndexStart,
        uint32_t arrayIndexEnd = 0u
    );
    // Submit the data of all uniforms that have been marked for submission.
    // If 'forceSubmitAllUniforms' == true, the data of all uniforms in the
    // block will be submitted regardless of whether they have been marked for
    // submission or not
    void submitUniforms(bool forceSubmitAllUniforms=false);
    
    virtual void bind() = 0;
    virtual void unbind() = 0;
    virtual void setBindingPoint(uint32_t) = 0;
    // GLSL declaration of this buffer's uniform block. Every uniform that
    // takes space in this buffer is declared, unnamed ones under a placeholder
    // name that beings with the specified 'unnamedUniformPrefix'
    virtual std::string shaderSource
    (
        std::string unnamedUniformPrefix = "unnamedUniform"
    ) const = 0;
};

//----------------------------------------------------------------------------//

class ShaderStorageBuffer
{
protected :
    uint32_t id_;
    uint32_t size_;
    ShaderStorageBuffer(uint32_t size=0):id_(0), size_(size){};
public :
    virtual ~ShaderStorageBuffer(){}
    static UniquePtr<ShaderStorageBuffer> create(uint32_t size);
    uint32_t id() const {return id_;}
    virtual bool canRunOnDeviceInUse() const = 0;
    virtual void bind() = 0;
    virtual void unbind() = 0;
    virtual void setBindingPoint(uint32_t) = 0;
    virtual bool isBoundToBindingPoint(uint32_t) const = 0;
    // Maps a range of the GPU-side buffer data to a permanent CPU-side address.
    // When used, any previous mappings are invalidated. This mapping is
    // persistent
    virtual void* mapData
    (
        uint32_t size = 0,
        uint32_t offset = 0
    ) = 0;
    virtual void memoryBarrier() = 0;
    virtual void fenceSync() = 0;
};

//----------------------------------------------------------------------------//

class GraphicsBuffer
{
protected :

    // Element count of the buffer (vertices, indices, etc.)
    uint32_t count_;

    //
    uint32_t id_;

    // Protected constructor
    GraphicsBuffer():count_(0),id_(0){}
    
    // Deleted all other constructors
    GraphicsBuffer(const GraphicsBuffer&) = delete;
    GraphicsBuffer& operator=(const GraphicsBuffer& other) = delete;
    GraphicsBuffer(GraphicsBuffer&&) = delete;
    GraphicsBuffer& operator=(GraphicsBuffer&& other) = delete;

public :

    virtual ~GraphicsBuffer(){}

    virtual void bind() = 0;
    virtual void unbind() = 0;

    // Accessors
    uint32_t count() const {return count_;}
    uint32_t id() const {return id_;}

    bool operator==(const GraphicsBuffer& rhs) const
    {
        return id_ == rhs.id();
    }

};

//----------------------------------------------------------------------------//

class VertexBufferLayout
{
public:

    struct Attribute
    {
        enum class Type
        {
            Bool,
            UInt,
            Int,
            Int2,
            Int3,
            Int4,
            Float,
            Float2,
            Float3,
            Float4,
            Mat3,
            Mat4
        };
        uint32_t size;
        uint32_t nCmpts;
        Type type;
        typedef void* ValueType;
    };

    #define DEFINE_ATTRIBUTE(customType, nativeType, nComponents)           \
        struct customType : Attribute                                       \
        {                                                                   \
            customType()                                                    \
            {                                                               \
                size=nComponents*sizeof(nativeType);                        \
                nCmpts=nComponents;                                         \
                type=Type::customType;                                      \
            }                                                               \
        };                                      
    DEFINE_ATTRIBUTE(Bool,        bool,     1)
    DEFINE_ATTRIBUTE(UInt,        uint32_t, 1)
    DEFINE_ATTRIBUTE(Int,         int,      1)
    DEFINE_ATTRIBUTE(Int2,        int,      2)
    DEFINE_ATTRIBUTE(Int3,        int,      3)
    DEFINE_ATTRIBUTE(Int4,        int,      4)
    DEFINE_ATTRIBUTE(Float,       float,    1)
    DEFINE_ATTRIBUTE(Float2,      float,    2)
    DEFINE_ATTRIBUTE(Float3,      float,    3)
    DEFINE_ATTRIBUTE(Float4,      float,    4)
    DEFINE_ATTRIBUTE(Mat3,        float,    9)
    DEFINE_ATTRIBUTE(Mat4,        float,    16)

    struct Element
    {
        std::string name;
        Attribute attribute;
        bool normalized;
        uint32_t offset = 0;
        uint32_t location = 0;
        Element(std::string& n, Attribute& a, bool norm=false)
        {
            name = n;
            attribute = a;
            normalized = norm;
        }
        Element(std::string&& n, Attribute&& a, bool norm=false)
        {
            name = n;
            attribute = a;
            normalized = norm;
        }
    };
protected:
    uint32_t stride_;
    std::vector<Element> elements_;
public:
    VertexBufferLayout(const std::initializer_list<Element>& elements);
    const std::vector<Element>& elements() const {return elements_;}
    uint32_t stride() const {return stride_;}
};

//----------------------------------------------------------------------------//

class VertexArray;

typedef std::vector<VertexArray*> VertexArrayPtrVector;

class VertexBuffer : public GraphicsBuffer
{
protected:

    // Parent vertex arrays that reference this buffer (only for OpenGL, really)
    VertexArrayPtrVector vertexArrays_;

    // Layout of this vertex buffer (always tied to the shader)
    UniquePtr<VertexBufferLayout> layout_;

    virtual void setLayout(const VertexBufferLayout&) = 0;

public:

    // Static virtual-like constructor
    static UniquePtr<VertexBuffer> create(float*, uint32_t);
    
    virtual ~VertexBuffer();
    
    void setLayout
    (
        const std::initializer_list<VertexBufferLayout::Element>& elements
    );
    void setLayout();

    virtual void updateVertices(float*, uint32_t) = 0;

    VertexArrayPtrVector& vertexArrays(){return vertexArrays_;}
};

//----------------------------------------------------------------------------//

class IndexBuffer : public GraphicsBuffer
{
protected:

    // Parent vertex arrays that reference this buffer (only for OpenGL, really)
    VertexArrayPtrVector vertexArrays_;

public:

    // Static virtual-like constructor
    static UniquePtr<IndexBuffer> create(uint32_t*, uint32_t);
    
    virtual ~IndexBuffer();

    virtual void updateIndices(uint32_t*, uint32_t) = 0;

    VertexArrayPtrVector& vertexArrays(){return vertexArrays_;}
};

//----------------------------------------------------------------------------//

typedef std::vector<VertexBuffer*> VertexBufferPtrVector;

// A vertex array is not really a buffer but the inheritance is kinda useful 
// here as most members are the same
class VertexArray : public GraphicsBuffer
{
protected:

    //
    static VertexArray* activeOne_;
    
    // List of vertex buffers bound to this VertexArray
    VertexBufferPtrVector vertexBuffers_;

    // Index buffer bound to this VertexArray
    IndexBuffer* indexBuffer_ = nullptr;

public:

    static VertexArray*& activeOne(){return activeOne_;}

    static UniquePtr<VertexArray> create();
    
    virtual ~VertexArray(){}
    
    virtual void bindVertexBuffer(VertexBuffer*) = 0;
    virtual void unbindVertexBuffer(VertexBuffer*) = 0;
    virtual void bindIndexBuffer(IndexBuffer*) = 0;
    virtual void unbindIndexBuffer() = 0;

    VertexBufferPtrVector& vertexBuffers(){return vertexBuffers_;}
    IndexBuffer*& indexBuffer(){return indexBuffer_;}

};

}

#endif