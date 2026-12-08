/*
 _____________________
|                     |  This file is part of ShaderThing - A GUI-based live
|   ___  _________    |  shader editor by Stefan Radman (a.k.a., virmodoetiae).
|  /\  \/\__    __\   |  For more information, visit:
|  \ \  \/__/\  \_/   |
|   \ \__   \ \  \    |  https://github.com/virmodoetiae/shaderthing
|    \/__/\  \ \  \   |
|        \ \__\ \__\  |  SPDX-FileCopyrightText:    2026 Stefan Radman
|  Ↄ|C    \/__/\/__/  |                             sradman@protonmail.com
|  Ↄ|C                |  SPDX-License-Identifier:   Zlib
|_____________________|

*/

#pragma once

#include <array>

#include "vir/include/vir.h"

#include "shaderthing/include/helpers.h"
#include "shaderthing/include/typedefs.h"

namespace ShaderThing
{

typedef vir::TextureBuffer::WrapMode       WrapMode;
typedef vir::TextureBuffer::FilterMode     FilterMode;
typedef vir::TextureBuffer::InternalFormat InternalFormat;
typedef vir::TextureBuffer::ImageBindMode  ImageBindMode;
typedef vir::TextureBuffer::DataType       DataType;

class DeferredActionBuffer;
class FileDialog;
class Layer;
class ObjectIO;
class Uniform;

class Texture2DResource;
class AnimatedTexture2DResource;
class CubemapResource;
class LayerResource;

class ResourceName
{
protected:
    // 
    std::string*       namePtr_  = nullptr;
    const std::string* cNamePtr_ = nullptr;
public:
    ResourceName();
    ~ResourceName();
    DELETE_COPY(ResourceName)
    std::string* const& namePtr() const {return namePtr_;}
    std::string         name() const;
    void                set(const std::string& name);
    void                set(const std::string* namePtr);  
};

class Resource
{
public:

    enum class Type
    {
        Texture2D,
        Texture3D,
        AnimatedTexture2D,
        Cubemap,
        Framebuffer
    };
    struct UpdateArgs
    {
        const float time;
        const float timeStep;
    };

protected:

    const Type            type_;
    ResourceName          name_;
    int                   textureUnit_   = -1;
    int                   imageUnit_     = -1;
    // List of uniforms using this resource as value
    std::vector<Uniform*> clientUniforms_ = {};
    
    Resource(Type type) : type_(type) {};
    DELETE_COPY(Resource)

    void setThisInClientUniforms();

public:
    
    virtual ~Resource();

    bool                   isMarkedForDeletion = false;
    
    Type                   type() const {return type_;}
    unsigned int           textureUnit() const {return textureUnit_;}
    unsigned int           imageUnit() const {return imageUnit_;}
    
    std::string            name() const {return name_.name();}
    std::string* const&    namePtr() const {return name_.namePtr();}
    void                   setName(const std::string& name) {name_.set(name);}
    void                   setName(const std::string* pName) {name_.set(pName);}
    void                   addClientUniform(Uniform* u);
    void                   removeClientUniform(Uniform* u);
    bool                   isUsedByUniform(const Uniform *u) const;

    virtual void           saveTo(ObjectIO& io) = 0;
    virtual void           update(const UpdateArgs& args) {};
    
    virtual void           bind(unsigned int unit) = 0;
    virtual void           bindImage
    (
        unsigned int unit, 
        unsigned int level, 
        ImageBindMode bindMode
    ) = 0;
    virtual void           unbind() = 0;
    virtual void           unbindImage() = 0;
    virtual unsigned int   id() const = 0;
    virtual unsigned int   width() const = 0;
    virtual unsigned int   height() const = 0;
    virtual unsigned int   depth() const {return 1;}
    virtual unsigned int   nChannels() const = 0;
    virtual WrapMode       wrapMode(int index) const = 0;
    virtual FilterMode     magFilterMode() const = 0;
    virtual FilterMode     minFilterMode() const = 0;
    virtual InternalFormat internalFormat() const = 0;
    virtual DataType       dataType() const = 0;
    virtual std::string    internalFormatName() const = 0;
    virtual uint64_t       maxMemoryFootprint() const = 0;
    virtual bool           isInternalFormatUnsigned() const = 0;
    virtual void           setWrapMode(int index, WrapMode mode) = 0;
    virtual void           setMagFilterMode(FilterMode mode) = 0;
    virtual void           setMinFilterMode(FilterMode mode) = 0;
    virtual void           updateMipmap() = 0;

    static const std::map<Resource::Type, const char*> typeToName;

    static FileDialog fileDialog;

    // GUI ---------------------------------------------------------------------

    struct GUI
    {
        bool isOpen = false;
        bool isDetachedFromControlPanel = false;
    };
    static GUI gui;

    bool                   renderActionsButtonGui
    (
        UPtrVector<Resource>& resources, 
        DeferredActionBuffer& dab
    );
    virtual bool           renderSettingsGui
    (
        const UPtrVector<Resource>& resources,
        DeferredActionBuffer& dab
    );
    virtual void           renderReplaceButtonGui
    (
        const UPtrVector<Resource>& resources, 
        DeferredActionBuffer& dab
    ){}
    
};

//----------------------------------------------------------------------------//

// Base class for all resource classes wrapping a vir::NativeType type that 
// manage/own the native type directly
template <typename NativeType>
class ManagedResource : public Resource
{
protected:

    UPtr<NativeType> native_;

    ManagedResource(Type type) : Resource(type) {}
    DELETE_COPY(ManagedResource)

public:

    // If true, the current contents of this Resource (including any changes
    // made to them by shaders, e.g., via imageStore) are saved to the project
    // file and recovered on project load. Else, only its settings (resolution,
    // internal format, etc.) are saved, and a blank Resource is created on
    // project load. Set to true whenever contents are loaded from file data or
    // copied from other Resources, to false when a blank Resource is created,
    // and freely editable by the user. Ignored by AnimatedTexture2DResource,
    // which is always saved
    bool saveContents = true;

public:

    virtual ~ManagedResource();

    NativeType* native() {return native_.get();}

    void bind(unsigned int unit) override 
    {
        native_->bind(unit); 
        textureUnit_ = unit;
    }
    void unbind() override
    {
        native_->unbind(); 
        textureUnit_ = -1;
    }
    void bindImage
    (
        unsigned int unit, 
        unsigned int level, 
        ImageBindMode bindMode
    ) override 
    {
        native_->bindImage(unit, level, bindMode); 
        imageUnit_ = unit;
    }
    void unbindImage() override 
    {
        native_->unbindImage(); 
        imageUnit_ = -1;
    };
    unsigned int id() const override 
    {
        return native_->id();
    }
    unsigned int width() const override 
    {
        return native_->width();
    }
    unsigned int height() const override 
    {
        return native_->height();
    }
    unsigned int nChannels() const override 
    {
        return native_->nChannels();
    }
    WrapMode wrapMode(int index) const override 
    {
        return native_->wrapMode(index);
    }
    FilterMode magFilterMode() const override 
    {
        return native_->magFilterMode();
    }
    FilterMode minFilterMode() const override 
    {
        return native_->minFilterMode();
    }
    InternalFormat internalFormat() const override 
    {
        return native_->internalFormat();
    }
    DataType dataType() const override 
    {
        return native_->dataType();
    }
    std::string 
    internalFormatName() const override 
    {
        return vir::TextureBuffer::internalFormatToShortName.at
        (
            native_->internalFormat()
        );
    }
    bool isInternalFormatUnsigned() const override 
    {
        return native_->isInternalFormatUnsigned();
    }
    uint64_t maxMemoryFootprint() const override 
    {
        return native_->maxMemoryFootprint();
    }
    void setWrapMode(int index, WrapMode mode) override 
    {
        native_->setWrapMode(index, mode);
    }
    void setMagFilterMode(FilterMode mode) override 
    {
        native_->setMagFilterMode(mode);
    }
    void setMinFilterMode(FilterMode mode) override 
    {
        native_->setMinFilterMode(mode);
    }
    void updateMipmap() override
    {
        native_->updateMipmap(true);
    }
};

//----------------------------------------------------------------------------//

template <typename NativeType>
class TextureNDResource : public ManagedResource<NativeType>
{
public:

    struct EditorGuiData
    {
        InternalFormat internalFormat = InternalFormat::RGBA_SF_32;
        virtual uint64_t nPixels() const = 0;
        virtual void reset(TextureNDResource<NativeType>& ref) = 0;
        virtual bool isUnedited(TextureNDResource<NativeType>& ref) = 0;
        virtual bool renderResolutionEditorGui(int maxSize=4096) = 0;
        bool renderInternalFormatSelectorGui();
    };

protected:

    EditorGuiData& edg_;

    TextureNDResource(Resource::Type type, EditorGuiData& edg) :
        ManagedResource<NativeType>(type), edg_(edg) {}

    DELETE_COPY(TextureNDResource)

public:

    bool autoUpdateMipmap = false;

    ~TextureNDResource();

    virtual bool set(EditorGuiData& edg) = 0;

    static bool renderEditorGui(EditorGuiData& egd, int labelWidth);

    bool renderResizeOrReformatGui();
};

//----------------------------------------------------------------------------//

class Texture2DResource : public TextureNDResource<vir::TextureBuffer2D>
{
    mutable WPtrVector<Resource>  clientResources_;
    
    Texture2DResource() : TextureNDResource(Type::Texture2D, editorGuiData_) {}
    DELETE_COPY(Texture2DResource)

public:
    
    static UPtr<Texture2DResource> create(const std::string& filepath);
    static UPtr<Texture2DResource> create
    (
        const unsigned char* data, 
        unsigned int size
    );
    static UPtr<Texture2DResource> create
    (
        unsigned int width, 
        unsigned int height, 
        InternalFormat internalFormat
    );

    ~Texture2DResource();

    virtual void saveTo(ObjectIO& io) override;
    static UPtr<Texture2DResource> loadFrom(const ObjectIO& io);
    
    bool set(const std::string& filepath);
    bool set(const unsigned char* data, unsigned int size);
    bool set(unsigned int width, unsigned int height, InternalFormat format);
    void update(const UpdateArgs& args) override;
    
    void readData(unsigned char*& data, bool allocate=false) const;
    void readData(unsigned int*& data, bool allocate=false) const;
    void readData(float*& data, bool allocate=false) const;
    
    const WPtrVector<Resource>& clientResources() const
    {
        return clientResources_;
    }
    void addClientResource(WPtr<Resource> resource) const;
    // By raw pointer so that it can be called from the destructor of the
    // client resource, when the WPtrs to it have already expired
    void removeClientResource(const Resource* resource) const;

    // GUI ---------------------------------------------------------------------

    struct EditorGuiData : TextureNDResource::EditorGuiData
    {
        glm::ivec2 resolution = {1, 1};
        uint64_t nPixels() const 
        {
            return uint64_t(resolution.x)*uint64_t(resolution.y);
        }
        void reset(TextureNDResource<vir::TextureBuffer2D>& ref);
        bool isUnedited(TextureNDResource<vir::TextureBuffer2D>& ref);
        bool renderResolutionEditorGui(int maxSize=4096);
    };

    static UPtr<Texture2DResource> create
    (
        const EditorGuiData& egd
    )
    {
        return Texture2DResource::create
        (
            egd.resolution.x,
            egd.resolution.y,
            egd.internalFormat
        );
    }

protected:

    EditorGuiData editorGuiData_;
    bool set(TextureNDResource<vir::TextureBuffer2D>::EditorGuiData& edg);

public:

    static bool renderEditorButtonGui
    (
        EditorGuiData& egd, 
        const UPtrVector<Resource>& resources,
        const std::string& label
    );

    void renderReplaceButtonGui
    (
        const UPtrVector<Resource>& resources, 
        DeferredActionBuffer& dab
    ) override;

    void renderClientResourceLock();
};

//----------------------------------------------------------------------------//

class AnimatedTexture2DResource : 
    public ManagedResource<vir::AnimatedTextureBuffer2D>, 
    public vir::EnableWeakFromThis<AnimatedTexture2DResource>
{
    std::vector<WPtr<Texture2DResource>> unmanagedFrames_;
    // Data of the (GIF) file this animation was loaded from, if any, which is
    // saved as-is to the project file
    std::vector<unsigned char> initialData_ = {};

    AnimatedTexture2DResource() : ManagedResource(Type::AnimatedTexture2D) {}

    // Unregisters this animation as a client of its frames and clears them
    void releaseFrames();
    AnimatedTexture2DResource(const AnimatedTexture2DResource&)=delete;
    AnimatedTexture2DResource& 
        operator=(const AnimatedTexture2DResource&)=delete;

public:

    bool  autoUpdateMipmap             = false;
    bool  isAnimationPaused            = false;
    bool  isAnimationBoundToGlobalTime = false;
    float cachedTime                   = 0.f;

    static UPtr<AnimatedTexture2DResource> create(const std::string& filepath);
    static UPtr<AnimatedTexture2DResource> create
    (
        const unsigned char* data, 
        unsigned int size
    );
    static UPtr<AnimatedTexture2DResource> create
    (
        const std::vector<WPtr<Texture2DResource>>& frames
    );

    ~AnimatedTexture2DResource();

    virtual void saveTo(ObjectIO& io) override;
    static UPtr<AnimatedTexture2DResource> loadFrom
    (
        const ObjectIO& io,
        const std::vector<UPtr<Resource>>& resources
    );

    bool set(const std::string& filepath);
    bool set(const unsigned char* data, unsigned int size);
    bool set(const std::vector<WPtr<Texture2DResource>>& animationFrames);
    void update(const UpdateArgs& args) override;
    
    unsigned int frameId() const 
    {
        return native_->frameId();
    }
    const std::vector<WPtr<Texture2DResource>>& unmanagedFrames() const 
    {
        return unmanagedFrames_;
    }

    // GUI ---------------------------------------------------------------------

    struct EditorGuiData
    {
        std::vector<WPtr<Texture2DResource>> unmanagedFrames;
        std::vector<std::string> orderedUnmanagedFrameNames;
        glm::uvec2 frameResolution = {0u, 0u};
    };

    static UPtr<AnimatedTexture2DResource> create
    (
        const EditorGuiData& egd
    )
    {
        return AnimatedTexture2DResource::create
        (
            egd.unmanagedFrames
        );
    }

protected:

    EditorGuiData editorGuiData_;

public:

    static bool renderEditorButtonGui
    (
        EditorGuiData& egd, 
        const UPtrVector<Resource>& resources,
        const std::string& label
    );


    void renderReplaceButtonGui
    (
        const UPtrVector<Resource>& resources, 
        DeferredActionBuffer& dab
    ) override;
};

//----------------------------------------------------------------------------//

class CubemapResource : 
    public ManagedResource<vir::CubeMapBuffer>, 
    public vir::EnableWeakFromThis<CubemapResource>
{
    CubemapResource(); // : ManagedResource(Type::Cubemap) {}
    DELETE_COPY(CubemapResource)
    
public:

    ~CubemapResource();

    static UPtr<CubemapResource> create(const std::string& filepath);
    static UPtr<CubemapResource> create
    (
        const unsigned char* data, 
        unsigned int size
    );
    static UPtr<CubemapResource> create
    (
        const std::array<WPtr<Texture2DResource>, 6>& faces
    );
    // Blank cubemap with square faces of side size faceSize
    static UPtr<CubemapResource> create
    (
        unsigned int faceSize,
        InternalFormat internalFormat
    );

    virtual void saveTo(ObjectIO& io) override;
    static UPtr<CubemapResource> loadFrom
    (
        const ObjectIO& io,
        const std::vector<UPtr<Resource>>& resources
    );

    bool set(const std::string& filepath);
    bool set(const unsigned char* data, unsigned int size);
    // Copies the current contents of the faces, which must all be square, of
    // the same size and of the same internal format
    bool set(const std::array<WPtr<Texture2DResource>, 6>& faces);
    bool set(unsigned int faceSize, InternalFormat internalFormat);

    // GUI ---------------------------------------------------------------------

    // For the creation of a cubemap from Texture2D faces
    struct EditorGuiData
    {
        std::array<WPtr<Texture2DResource>, 6> selectedTextureResources{};
        glm::uvec2 faceResolution = {0, 0};
    };

    // For the creation of a blank cubemap
    struct BlankEditorGuiData
    {
        int faceSize = 256;
        InternalFormat internalFormat = InternalFormat::RGBA_SF_32;
    };

    static UPtr<CubemapResource> create
    (
        const EditorGuiData& egd
    )
    {
        return CubemapResource::create
        (
            egd.selectedTextureResources
        );
    }

    static UPtr<CubemapResource> create
    (
        const BlankEditorGuiData& egd
    )
    {
        return CubemapResource::create
        (
            (unsigned int)egd.faceSize,
            egd.internalFormat
        );
    }

protected:

    struct Preview
    {
        UPtr<vir::Framebuffer>   buffer;
        static UPtr<vir::Shader> shader;
        static UPtr<vir::Quad>   quad;
    };
    Preview preview_;

    EditorGuiData editorGuiData_;

public:

    void renderPreview();

    unsigned int previewId() const {return preview_.buffer->colorBufferId();}

    static bool renderEditorButtonGui
    (
        EditorGuiData& egd,
        const UPtrVector<Resource>& resources,
        const std::string& label
    );

    static bool renderEditorButtonGui
    (
        BlankEditorGuiData& egd,
        const UPtrVector<Resource>& resources,
        const std::string& label
    );

    void renderReplaceButtonGui
    (
        const UPtrVector<Resource>& resources,
        DeferredActionBuffer& dab
    ) override;
};

//----------------------------------------------------------------------------//

class Texture3DResource : public TextureNDResource<vir::TextureBuffer3D>
{
    Texture3DResource() : TextureNDResource(Type::Texture3D, editorGuiData_) {}
    DELETE_COPY(Texture3DResource)

public:

    // Currently, only from KTX2 files
    static UPtr<Texture3DResource> create(const std::string& filepath);
    static UPtr<Texture3DResource> create
    (
        const unsigned char* data,
        unsigned int size
    );
    static UPtr<Texture3DResource> create
    (
        unsigned int width,
        unsigned int height,
        unsigned int depth,
        InternalFormat internalFormat
    );

    ~Texture3DResource();

    virtual void saveTo(ObjectIO& io) override;
    static UPtr<Texture3DResource> loadFrom(const ObjectIO& io);

    bool set(const std::string& filepath);
    bool set(const unsigned char* data, unsigned int size);
    bool set
    (
        unsigned int width, 
        unsigned int height, 
        unsigned int depth, 
        InternalFormat internalFormat
    );
    void update(const UpdateArgs& args);
    
    void readData(unsigned char*& data, bool allocate=false) const;
    void readData(unsigned int*& data, bool allocate=false) const;
    void readData(float*& data, bool allocate=false) const;
    unsigned int depth() const override {return native_->depth();}

    // GUI ---------------------------------------------------------------------

    struct EditorGuiData : TextureNDResource::EditorGuiData
    {
        glm::ivec3 resolution = {1, 1, 1};
        uint64_t nPixels() const 
        {
            return uint64_t(resolution.x)*uint64_t(resolution.y);
        }
        void reset(TextureNDResource<vir::TextureBuffer3D>& ref);
        bool isUnedited(TextureNDResource<vir::TextureBuffer3D>& ref);
        bool renderResolutionEditorGui(int maxSize=4096);
    };

    static UPtr<Texture3DResource> create
    (
        const EditorGuiData& egd
    )
    {
        return Texture3DResource::create
        (
            egd.resolution.x,
            egd.resolution.y,
            egd.resolution.z,
            egd.internalFormat
        );
    }

protected:

    EditorGuiData editorGuiData_;
    bool set(TextureNDResource<vir::TextureBuffer3D>::EditorGuiData& edg);

public:

    static bool renderEditorButtonGui
    (
        EditorGuiData& egd, 
        const UPtrVector<Resource>& resources,
        const std::string& label
    );

};

//----------------------------------------------------------------------------//

class Layer;

class LayerResource : public Resource
{
    WPtr<Layer>        layer_;
    vir::Framebuffer** native_ = nullptr;
    LayerResource() : Resource(Type::Framebuffer) {}

public:

    static UPtr<LayerResource> create
    (
        WPtr<Layer> layer
    );

    ~LayerResource();

    virtual void saveTo(ObjectIO& io) override {(void)io;}
    
    bool set(WPtr<Layer> layer);
    
    void bind(unsigned int unit) override 
    {
        (*native_)->bindColorBuffer(unit); 
        textureUnit_=unit;
    }
    void unbind() override 
    {
        (*native_)->unbindColorBuffer(); 
        textureUnit_=-1;
    };
    void bindImage
    (
        unsigned int unit, 
        unsigned int level, 
        ImageBindMode mode
    ) override 
    {
        (*native_)->bindColorBufferToImage(unit, level, mode); 
        imageUnit_=unit;
    }
    void unbindImage() override 
    {
        (*native_)->unbindColorBufferFromImage(); 
        imageUnit_=-1;
    };
    const WPtr<Layer>& layer() const {return layer_;}
    unsigned int id() const override 
    {
        return (*native_)->colorBufferId();
    }
    unsigned int width() const override 
    {
        return (*native_)->width();
    }
    unsigned int height() const override 
    {
        return (*native_)->height();
    }
    unsigned int nChannels() const override 
    {
        return (*native_)->colorBufferNChannels();
    }
    WrapMode wrapMode(int index) const override 
    {
        return (*native_)->colorBufferWrapMode(index);
    }
    FilterMode magFilterMode() const override 
    {
        return (*native_)->colorBufferMagFilterMode();
    }
    FilterMode minFilterMode() const override 
    {
        return (*native_)->colorBufferMinFilterMode();
    }
    InternalFormat internalFormat() const override 
    {
        return (*native_)->colorBufferInternalFormat();
    }
    DataType dataType() const override 
    {
        return (*native_)->colorBufferDataType();
    }
    std::string internalFormatName() const override 
    {
        return vir::TextureBuffer::internalFormatToShortName.at
        (
            (*native_)->colorBufferInternalFormat()
        );
    }
    uint64_t maxMemoryFootprint() const override 
    {
        return 0;
    }
    bool isInternalFormatUnsigned() const override 
    {
        return false;
    }
    void setWrapMode(int index, WrapMode mode) override 
    {
        (*native_)->setColorBufferWrapMode(index, mode);
    }
    void setMagFilterMode(FilterMode mode) override 
    {
        (*native_)->setColorBufferMagFilterMode(mode);
    }
    void setMinFilterMode(FilterMode mode) override 
    {
        (*native_)->setColorBufferMinFilterMode(mode);
    }
    void updateMipmap() override 
    {
        (*native_)->updateColorBufferMipmap(true);
    }
    bool renderSettingsGui
    (
        const UPtrVector<Resource>& resources,
        DeferredActionBuffer& dab
    ) override;
};

}

extern template class ShaderThing::TextureNDResource<vir::TextureBuffer2D>;
extern template class ShaderThing::TextureNDResource<vir::TextureBuffer3D>;