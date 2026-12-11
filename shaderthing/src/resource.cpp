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

#include "vir/include/vir.h"
#include "vir/include/vgraphics/vmisc/vktx2.h"

#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/objectio.h"
#include "shaderthing/include/resource.h"
#include "shaderthing/include/uniform.h"

namespace ShaderThing
{

const std::map<Resource::Type, const char*> Resource::typeToName =
{
    {Resource::Type::Texture2D,         "Texture-2D"},
    {Resource::Type::AnimatedTexture2D, "Animation-2D"},
    {Resource::Type::Cubemap,           "Cubemap"},
    {Resource::Type::Texture3D,         "Texture-3D"},
    {Resource::Type::Framebuffer,       "Layer"}
};

Resource::GUI Resource::gui = {};

UPtr<vir::Shader> CubemapResource::Preview::shader;

UPtr<vir::Quad> CubemapResource::Preview::quad;

//----------------------------------------------------------------------------//

ResourceName::ResourceName()
{
    namePtr_ = new std::string(Helpers::randomString(6));
}

//----------------------------------------------------------------------------//

ResourceName::~ResourceName()
{
    if (namePtr_)
        delete namePtr_;
}

//----------------------------------------------------------------------------//

std::string ResourceName::name() const
{
    return 
        namePtr_ == nullptr ? 
        (cNamePtr_ == nullptr ? "" : *cNamePtr_) : 
        *namePtr_;
}

//----------------------------------------------------------------------------//

void ResourceName::set(const std::string& name)
{
    if (namePtr_)
        delete namePtr_;
    namePtr_ = new std::string(name);
    cNamePtr_ = nullptr;
}

//----------------------------------------------------------------------------//

void ResourceName::set(const std::string* namePtr)
{
    if (namePtr_ != nullptr)
        delete namePtr_;
    namePtr_ = nullptr;
    cNamePtr_ = namePtr;
}

//----------------------------------------------------------------------------//

Resource::~Resource()
{
    for (auto& u : clientUniforms_)
        u->deleteValue(true);
}

//----------------------------------------------------------------------------//

void Resource::setThisInClientUniforms()
{
    const InternalFormat format0 = lastInternalFormat_;
    const InternalFormat format = internalFormat();
    lastInternalFormat_ = format;
    // Undefined on the first call, when the native is first created (and the
    // shaders using this resource, if any, are compiled after that anyways)
    if (format0 != InternalFormat::Undefined)
    {
        for (auto& u : clientUniforms_)
            if (changesUniformDeclaration(*u, format0, format))
                isShaderRecompilationRequested_ = true;
    }
    // On a copy, as setResourcePtr removes and re-adds each uniform to
    // clientUniforms_
    auto clientUniforms = clientUniforms_;
    for (auto* u : clientUniforms)
    {
        u->setResourcePtr(this);
        u->markForSubmissionToAllClientBuffers();
    }
}

//----------------------------------------------------------------------------//

bool Resource::consumeShaderRecompilationRequest()
{
    bool requested = isShaderRecompilationRequested_;
    isShaderRecompilationRequested_ = false;
    return requested;
}

//----------------------------------------------------------------------------//

bool Resource::changesUniformDeclaration
(
    const Uniform& u,
    InternalFormat format0,
    InternalFormat format1
)
{
    // Unnamed uniforms are not declared in the shaders at all
    if (format0 == format1 || u.name().size() == 0)
        return false;
    switch (u.type())
    {
        // Declared with the format qualifier, e.g., layout(rgba32f)
        case vir::Uniform::Type::Image2D :
        case vir::Uniform::Type::Image3D :
        case vir::Uniform::Type::ImageCube :
            return true;
        // Declared as e.g., usampler2D if unsigned, sampler2D otherwise
        case vir::Uniform::Type::Sampler2D :
        case vir::Uniform::Type::Sampler3D :
        case vir::Uniform::Type::SamplerCube :
        {
            const auto& isUnsigned =
                vir::TextureBuffer::internalFormatToIsUnsigned;
            return isUnsigned.at(format0) != isUnsigned.at(format1);
        }
        default :
            return false;
    }
}

//----------------------------------------------------------------------------//

void Resource::addClientUniform(Uniform* u) 
{
    if (!isUsedByUniform(u))
        clientUniforms_.emplace_back(u);
}

//----------------------------------------------------------------------------//

void Resource::removeClientUniform(Uniform* u) 
{
    clientUniforms_.erase
    (
        std::remove(clientUniforms_.begin(), clientUniforms_.end(), u), 
        clientUniforms_.end()
    );
}

//----------------------------------------------------------------------------//

bool Resource::isUsedByUniform(const Uniform* u) const 
{
    return 
        std::find(clientUniforms_.begin(), clientUniforms_.end(), u) != 
        clientUniforms_.end();
}

//----------------------------------------------------------------------------//

template <typename NativeType>
ManagedResource<NativeType>::~ManagedResource()
{
    if (native_ != nullptr)
    {
        if (textureUnit_ != -1)
            this->unbind();
        if (imageUnit_ != -1)
            this->unbindImage();
    }
}

//----------------------------------------------------------------------------//

template <typename NativeType>
TextureNDResource<NativeType>::~TextureNDResource()
{
}

//----------------------------------------------------------------------------//

UPtr<Texture2DResource> Texture2DResource::create(const std::string& filepath)
{
    auto resource = UPtr<Texture2DResource>(new Texture2DResource());
    if (resource->set(filepath))
        return resource;
    return vir::nullUniquePtr<Texture2DResource>();
}

//----------------------------------------------------------------------------//

UPtr<Texture2DResource> Texture2DResource::create
(
    const unsigned char* data, 
    unsigned int size
)
{
    auto resource = UPtr<Texture2DResource>(new Texture2DResource());
    if (resource->set(data, size))
        return resource;
    return vir::nullUniquePtr<Texture2DResource>();
}

//----------------------------------------------------------------------------//

UPtr<Texture2DResource> Texture2DResource::create
(
    unsigned int width, 
    unsigned int height, 
    InternalFormat internalFormat
)
{
    auto resource = UPtr<Texture2DResource>(new Texture2DResource());
    if (!resource->set(width, height, internalFormat))
        return vir::nullUniquePtr<Texture2DResource>();
    resource->saveContents = false;
    return resource;
}

//----------------------------------------------------------------------------//

Texture2DResource::~Texture2DResource()
{
}

//----------------------------------------------------------------------------//

void Texture2DResource::saveTo(ObjectIO& io)
{
    io.writeObjectStart(name().c_str());
    io.write("type", Resource::typeToName.at(type_));
    io.write("magFilterMode", (int)magFilterMode());
    io.write("minFilterMode", (int)minFilterMode());
    io.write("wrapModes", glm::ivec2((int)wrapMode(0), (int)wrapMode(1)));
    io.write("autoUpdateMipmap", autoUpdateMipmap);
    io.write("width", native_->width());
    io.write("height", native_->height());
    io.write("internalFormat", (int)native_->internalFormat());
    io.write("saveContents", saveContents);
    std::vector<unsigned char> fileData;
    if (saveContents && vir::encodeKtx2(*native(), fileData, nullptr))
        io.write("data", (const char*)fileData.data(), fileData.size(), true);
    io.writeObjectEnd();
}

//----------------------------------------------------------------------------//

UPtr<Texture2DResource> Texture2DResource::loadFrom(const ObjectIO& io)
{
    auto resource = UPtr<Texture2DResource>(new Texture2DResource());
    // The data is either KTX2 data or, in older projects, the data of the
    // image file the texture was loaded from
    bool hasData = io.hasMember("data");
    bool isSet = false;
    if (hasData)
    {
        // No copy needed, as set copies the data
        unsigned int dataSize;
        const char* data = io.read("data", false, &dataSize);
        isSet = resource->set((const unsigned char*)data, dataSize);
    }
    // Blank if the contents were not saved or could not be loaded
    if
    (
        !isSet &&
        io.hasMember("width") &&
        io.hasMember("height") &&
        io.hasMember("internalFormat")
    )
        isSet = resource->set
        (
            io.read<unsigned int>("width"),
            io.read<unsigned int>("height"),
            (InternalFormat)io.read<unsigned int>("internalFormat")
        );
    if (!isSet)
        return vir::nullUniquePtr<Texture2DResource>();
    resource->saveContents = io.readOrDefault<bool>("saveContents", hasData);
    resource->setName(io.name());
    resource->setMagFilterMode((FilterMode)io.read<int>("magFilterMode"));
    resource->setMinFilterMode((FilterMode)io.read<int>("minFilterMode"));
    auto wrapModes = io.read<glm::ivec2>("wrapModes");
    resource->setWrapMode(0, (WrapMode)wrapModes[0]);
    resource->setWrapMode(1, (WrapMode)wrapModes[1]);
    resource->autoUpdateMipmap = 
        io.readOrDefault<bool>("autoUpdateMipmap", false);
    return resource;
}

//----------------------------------------------------------------------------//

bool Texture2DResource::set(const std::string& filepath)
{
    auto fileData = Helpers::readFile(filepath);
    return set(fileData.data(), fileData.size());
}

//----------------------------------------------------------------------------//

bool Texture2DResource::set
(
    const unsigned char* data,
    unsigned int size
)
{
    // The file's own channels (RGB as RGBA, as GLSL has no 3-channel image
    // formats) and components: float for .hdr files, 8-bit normalized for
    // other images, the file's own for .ktx2 files (e.g., a texture saved
    // in a project, which thus keeps its format)
    auto native = vir::TextureBuffer2D::create
    (
        data, 
        size,
        InternalFormat::AUTO_NO_RGB
    );
    if (native == nullptr)
        return false;
    native_ = std::move(native);
    // Contents loaded from file data are worth saving by default
    saveContents = true;
    setThisInClientUniforms();
    return true;
}

//----------------------------------------------------------------------------//

bool Texture2DResource::set
(
    unsigned int width,
    unsigned int height,
    InternalFormat internalFormat
)
{
    auto native = vir::TextureBuffer2D::create
    (
        nullptr,
        width,
        height,
        internalFormat
    );
    if (native == nullptr)
        return false;
    native_ = std::move(native);
    setThisInClientUniforms();
    return true;
}

//----------------------------------------------------------------------------//

void Texture2DResource::update(const UpdateArgs& args)
{
    if (autoUpdateMipmap)
        native_->updateMipmap(true);
}

//----------------------------------------------------------------------------//

void Texture2DResource::readData(unsigned char*& data, bool allocate) const
{
    if (native_.valid())
        native_->readData(data, allocate);
}

//----------------------------------------------------------------------------//

void Texture2DResource::readData(unsigned int*& data, bool allocate) const
{
    if (native_.valid())
        native_->readData(data, allocate);
}

//----------------------------------------------------------------------------//

void Texture2DResource::readData(float*& data, bool allocate) const 
{
    if (native_.valid())
        native_->readData(data, allocate);
}

//----------------------------------------------------------------------------//

void Texture2DResource::addClientResource(WPtr<Resource> resource) const
{
    auto it = 
        std::find(clientResources_.begin(), clientResources_.end(), resource);
    if (it == clientResources_.end())
        clientResources_.emplace_back(resource);
}

//----------------------------------------------------------------------------//

void Texture2DResource::removeClientResource(const Resource* resource) const
{
    // Expired clients are removed as well, for good measure
    clientResources_.erase
    (
        std::remove_if
        (
            clientResources_.begin(),
            clientResources_.end(),
            [resource](const WPtr<Resource>& client)
            {
                return !client.valid() || client.getRaw() == resource;
            }
        ),
        clientResources_.end()
    );
}

//----------------------------------------------------------------------------//

UPtr<AnimatedTexture2DResource> AnimatedTexture2DResource::create
(
    const std::string& filepath
)
{
    auto resource = UPtr<AnimatedTexture2DResource>
    (
        new AnimatedTexture2DResource()
    );
    if (resource->set(filepath))
        return resource;
    return vir::nullUniquePtr<AnimatedTexture2DResource>();
}

//----------------------------------------------------------------------------//

UPtr<AnimatedTexture2DResource> AnimatedTexture2DResource::create
(
    const unsigned char* data, 
    unsigned int size
)
{
    auto resource = UPtr<AnimatedTexture2DResource>
    (
        new AnimatedTexture2DResource()
    );
    if (resource->set(data, size))
        return resource;
    return vir::nullUniquePtr<AnimatedTexture2DResource>();
}

//----------------------------------------------------------------------------//

UPtr<AnimatedTexture2DResource> AnimatedTexture2DResource::create
(
    const std::vector<WPtr<Texture2DResource>>& frames
)
{
    auto resource = UPtr<AnimatedTexture2DResource>
    (
        new AnimatedTexture2DResource()
    );
    if (resource->set(frames))
        return resource;
    return vir::nullUniquePtr<AnimatedTexture2DResource>();
}

//----------------------------------------------------------------------------//

AnimatedTexture2DResource::~AnimatedTexture2DResource()
{
    releaseFrames();
}

//----------------------------------------------------------------------------//

void AnimatedTexture2DResource::releaseFrames()
{
    for (auto& frame : unmanagedFrames_)
    {
        // A frame might have been destroyed already, e.g., when all resources
        // are destroyed on project closure
        if (frame.valid())
            frame->removeClientResource(this);
    }
    unmanagedFrames_.clear();
}

//----------------------------------------------------------------------------//

bool AnimatedTexture2DResource::set(const std::string& filepath)
{
    if (Helpers::fileExtension(filepath) != ".gif")
        return false;
    auto fileData = Helpers::readFile(filepath);
    return set(fileData.data(), fileData.size());
}

//----------------------------------------------------------------------------//

bool AnimatedTexture2DResource::set
(
    const unsigned char* data, 
    unsigned int size
)
{
    auto native = vir::AnimatedTextureBuffer2D::create
    (
        data,
        size,
        InternalFormat::AUTO_NO_RGB
    );
    if (native == nullptr)
        return false;
    native_ = std::move(native);
    releaseFrames();
    // Copies data to initialData_
    initialData_ = std::vector<unsigned char>(data, data + size);
    setThisInClientUniforms();
    return true;
}

//----------------------------------------------------------------------------//

bool AnimatedTexture2DResource::set
(
    const std::vector<WPtr<Texture2DResource>>& frames
)
{
    // Frames that no longer exist (e.g., not found on project load) are
    // skipped
    std::vector<WPtr<Texture2DResource>> validFrames;
    std::vector<vir::TextureBuffer2D*> nativeFrames;
    for(int i=0; i<(int)frames.size(); i++)
    {
        auto frame = frames[i].get();
        if (!frame)
            continue;
        validFrames.emplace_back(frames[i]);
        nativeFrames.emplace_back(frame->native());
    }
    if (nativeFrames.empty())
        return false;
    // Preserve settings if possible
    bool preserveSettings = native_.valid();
    float fps;
    WrapMode wrapModes[2] = {};
    FilterMode filterModes[2] = {};
    if (preserveSettings)
    {
        fps = native_->fps();
        wrapModes[0] = wrapMode(0);
        wrapModes[1] = wrapMode(1);
        filterModes[0] = minFilterMode();
        filterModes[1] = magFilterMode();
    }
    auto native = vir::AnimatedTextureBuffer2D::create
    (
        nativeFrames,
        false
    );
    if (native == nullptr)
        return false;
    // The native animation only holds raw pointers to the natives of its
    // frames, so the frames are locked (i.e., they cannot be deleted, replaced,
    // resized or reformatted) for as long as this animation uses them
    releaseFrames();
    WPtr<Resource> weakThis = weakFromThis();
    unmanagedFrames_ = std::move(validFrames);
    for (auto& frame : unmanagedFrames_)
        frame->addClientResource(weakThis);
    native_ = std::move(native);
    initialData_ = {};
    setThisInClientUniforms();
    if (preserveSettings)
    {
        native_->setFps(fps);
        setWrapMode(0, wrapModes[0]);
        setWrapMode(1, wrapModes[1]);
        setMinFilterMode(filterModes[0]);
        setMagFilterMode(filterModes[1]);
    }
    return true;
}

//----------------------------------------------------------------------------//

void AnimatedTexture2DResource::saveTo(ObjectIO& io)
{
    io.writeObjectStart(name().c_str());
    io.write("type", Resource::typeToName.at(type_));
    io.write("magFilterMode", (int)magFilterMode());
    io.write("minFilterMode", (int)minFilterMode());
    io.write("wrapModes", glm::ivec2((int)wrapMode(0), (int)wrapMode(1)));
    io.write("autoUpdateMipmap", autoUpdateMipmap);
    io.write("animationFps", native_->fps());
    io.write("animationFrameIndex", native_->frameIndex());
    io.write("animationPaused", isAnimationPaused);
    io.write("animationBoundToGlobalTime", isAnimationBoundToGlobalTime);
    if (initialData_.size() > 0) // it is a .gif
    {
        io.write
        (
            "data", 
            (const char*)initialData_.data(), 
            initialData_.size(), 
            true
        );
    }
    else // if it is an animation constructed from other resources
    {
        std::vector<std::string> frameNames(unmanagedFrames_.size());
        for (int i=0; i<(int)frameNames.size(); i++)
        {
            if (unmanagedFrames_[i].valid())
                frameNames[i] = unmanagedFrames_[i]->name();
        }
        io.write("frames", frameNames);
    }
    io.writeObjectEnd();
}

//----------------------------------------------------------------------------//

UPtr<AnimatedTexture2DResource> AnimatedTexture2DResource::loadFrom
(
    const ObjectIO& io,
    const std::vector<UPtr<Resource>>& resources
)
{
    auto resource = UPtr<AnimatedTexture2DResource>
    (
        new AnimatedTexture2DResource()
    );
    bool isSet = false;
    if (io.hasMember("data"))
    {
        // No copy needed, as set copies the data
        unsigned int size;
        const char* data = io.read("data", false, &size);
        isSet = resource->set((unsigned char*)data, size);
    }
    else if (io.hasMember("frames"))
    {
        auto frameNames = io.read<std::vector<std::string>>("frames");
        std::vector<WPtr<Texture2DResource>> referencedResources(frameNames.size());
        int i = 0;
        for (auto& frameName : frameNames)
        {
            for (auto& r : resources)
            {
                if 
                (
                    r->name() == frameName && 
                    r->type() == Resource::Type::Texture2D
                )
                    referencedResources[i] = r.getWeakAs<Texture2DResource>();
            }
            ++i;
        }
        isSet = resource->set(referencedResources);
    }
    if (!isSet)
        return vir::nullUniquePtr<AnimatedTexture2DResource>();
    resource->autoUpdateMipmap =
        io.readOrDefault<bool>("autoUpdateMipmap", false);
    
    resource->native_->setFps(io.read<float>("animationFps"));
    resource->native_->setFrameIndex(io.read<int>("animationFrameIndex"));
    resource->isAnimationPaused = io.read<bool>("animationPaused");
    resource->isAnimationBoundToGlobalTime = 
        io.read<bool>("animationBoundToGlobalTime");

    resource->setName(io.name());
    resource->setMagFilterMode((FilterMode)io.read<int>("magFilterMode"));
    resource->setMinFilterMode((FilterMode)io.read<int>("minFilterMode"));
    auto wrapModes = io.read<glm::ivec2>("wrapModes");
    resource->setWrapMode(0, (WrapMode)wrapModes[0]);
    resource->setWrapMode(1, (WrapMode)wrapModes[1]);
    return resource;
}

//----------------------------------------------------------------------------//

void AnimatedTexture2DResource::update(const UpdateArgs& args)
{
    if (isAnimationBoundToGlobalTime)
        native_->setTime(args.time);
    else if (!isAnimationPaused)
        native_->advanceTime(args.timeStep);
    if (autoUpdateMipmap)
        native_->updateMipmap(true);
}

//----------------------------------------------------------------------------//

CubemapResource::CubemapResource() :
    TextureNDResource<vir::CubeMapBuffer>(Type::Cubemap, blankEditorGuiData_)
{
    // Initialize preivew-related static members
    if (!CubemapResource::Preview::shader.valid())
    {
        // Its only sampler, cubemap, is bound to texture unit 0
        vir::ShaderBindingTable bindingTable;
        bindingTable.add("cubemap", vir::Uniform::Type::SamplerCube);
        std::string vertexSource =
            vir::Shader::currentContextShadingLanguageDirectives() +
R"(layout(location=0) in vec3 iqc;
layout(location=1) in vec2 itc;
out vec2 uv;
void main()
{
    uv = itc;
    gl_Position = vec4(iqc, 1.0);
})";
        std::string fragmentSource =
            vir::Shader::currentContextShadingLanguageDirectives()+
R"(in vec2 uv;                 // [0,1]^2 over the whole cross, y up
out vec4 fragColor;
)" + bindingTable.shaderSource() +
R"(void main()
{
    vec2 g = uv*vec2(4.0, 3.0);
    ivec2 cell = ivec2(floor(g));
    vec2 pq = 2.0*fract(g) - 1.0;   // p: right, q: up, both in [-1,1]
    float p = pq.x, q = pq.y;
    vec3 dir;
    if      (cell == ivec2(1,2)) dir = vec3(   p, 1.0,  -q); // +Y
    else if (cell == ivec2(1,0)) dir = vec3(   p,-1.0,   q); // -Y
    else if (cell.y == 1)
    {
        if      (cell.x == 0)    dir = vec3(-1.0,   q,   p); // -X
        else if (cell.x == 1)    dir = vec3(   p,   q, 1.0); // +Z
        else if (cell.x == 2)    dir = vec3( 1.0,   q,  -p); // +X
        else                     dir = vec3(  -p,   q,-1.0); // -Z
    }
    else { fragColor = vec4(0.0); return; }  // empty cell
    fragColor = textureLod(cubemap, dir, 0);
})";
        CubemapResource::Preview::shader =
            vir::Shader::create
            (
                vertexSource,
                fragmentSource,
                vir::Shader::ConstructFrom::SourceCode,
                bindingTable
            );
    }
    if (!CubemapResource::Preview::quad.valid())
        CubemapResource::Preview::quad = UPtr<vir::Quad>(new vir::Quad(2,2,0));
    preview_.buffer = vir::Framebuffer::create(256,192);
}

//----------------------------------------------------------------------------//

UPtr<CubemapResource> CubemapResource::create(const std::string& filepath)
{
    auto resource = UPtr<CubemapResource>(new CubemapResource());
    if (resource->set(filepath))
        return resource;
    return vir::nullUniquePtr<CubemapResource>();
}

//----------------------------------------------------------------------------//

UPtr<CubemapResource> CubemapResource::create
(
    const unsigned char* data, 
    unsigned int size
)
{
    auto resource = UPtr<CubemapResource>(new CubemapResource());
    if (resource->set(data, size))
        return resource;
    return vir::nullUniquePtr<CubemapResource>();
}

//----------------------------------------------------------------------------//

UPtr<CubemapResource> CubemapResource::create
(
    const std::array<WPtr<Texture2DResource>, 6>& faces
)
{
    auto resource = UPtr<CubemapResource>(new CubemapResource());
    if (resource->set(faces))
    {
        return resource;
    }
    return vir::nullUniquePtr<CubemapResource>();
}

//----------------------------------------------------------------------------//

UPtr<CubemapResource> CubemapResource::create
(
    unsigned int faceSize,
    InternalFormat internalFormat
)
{
    auto resource = UPtr<CubemapResource>(new CubemapResource());
    if (!resource->set(faceSize, internalFormat))
        return vir::nullUniquePtr<CubemapResource>();
    resource->saveContents = false;
    return resource;
}

//----------------------------------------------------------------------------//

CubemapResource::~CubemapResource()
{
}

//----------------------------------------------------------------------------//

bool CubemapResource::set(const std::string& filepath)
{
    auto fileData = Helpers::readFile(filepath);
    return set(fileData.data(), fileData.size());
}

//----------------------------------------------------------------------------//

bool CubemapResource::set(const unsigned char* data, unsigned int size)
{
    auto native = vir::CubeMapBuffer::create
    (
        data, 
        size,
        InternalFormat::AUTO_NO_RGB
    );
    if (native == nullptr)
        return false;
    native_ = std::move(native);
    // Contents loaded from file data are worth saving by default
    saveContents = true;
    isCreatedFromFaces_ = false;
    sourceFaces_ = {};
    setThisInClientUniforms();
    return true;
}

//----------------------------------------------------------------------------//

bool CubemapResource::set
(
    const std::array<WPtr<Texture2DResource>, 6>& faces
)
{
    const vir::TextureBuffer2D* nativeFaces[6];
    for (int i=0; i<6; i++)
    {
        auto& face = faces[i];
        if (!face.valid())
            return false;
        nativeFaces[i] = face->native();
    }
    if (!vir::CubeMapBuffer::validFaces(nativeFaces))
        return false;
    // Faces of different internal formats are only supported if all of them
    // are 8-bit normalized, in which case they are all expanded to RGBA (e.g.,
    // cubemaps of older projects, whose faces are now loaded with the channel
    // count of their image files)
    auto isUni8 = [](InternalFormat format)
    {
        return
            format == InternalFormat::R_UNI_8 ||
            format == InternalFormat::RG_UNI_8 ||
            format == InternalFormat::RGB_UNI_8 ||
            format == InternalFormat::RGBA_UNI_8;
    };
    InternalFormat internalFormat = nativeFaces[0]->internalFormat();
    for (int i=1; i<6; i++)
    {
        if (nativeFaces[i]->internalFormat() == internalFormat)
            continue;
        for (int j=0; j<6; j++)
            if (!isUni8(nativeFaces[j]->internalFormat()))
                return false;
        internalFormat = InternalFormat::RGBA_UNI_8;
        break;
    }
    // Read back the current contents of each face (thus including blank faces
    // or faces modified by shaders), as raw texels of the face's own internal
    // format
    const unsigned int faceSize = nativeFaces[0]->width();
    std::vector<unsigned char> faceData[6];
    const unsigned char* faceDataPtrs[6];
    for (int i=0; i<6; i++)
    {
        auto face = faces[i]->native();
        const InternalFormat faceFormat = face->internalFormat();
        const size_t rowSize =
            size_t(faceSize)*
            vir::TextureBuffer::internalFormatToBytes.at(faceFormat);
        faceData[i].resize(rowSize*faceSize);
        switch (face->dataType())
        {
            case DataType::UnsignedChar :
            {
                unsigned char* data = faceData[i].data();
                face->readData(data);
                break;
            }
            case DataType::UnsignedInt :
            {
                unsigned int* data = (unsigned int*)faceData[i].data();
                face->readData(data);
                break;
            }
            case DataType::Float :
            {
                float* data = (float*)faceData[i].data();
                face->readData(data);
                break;
            }
        }
        // 2D textures are read back bottom row first, while cubemap faces
        // start from their top row
        for (unsigned int row=0; row<faceSize/2; row++)
            std::swap_ranges
            (
                faceData[i].begin() + row*rowSize,
                faceData[i].begin() + (row+1)*rowSize,
                faceData[i].begin() + (faceSize-1-row)*rowSize
            );
        // Expansion to RGBA, with the same channel swizzling used when
        // sampling the face itself
        if (faceFormat != internalFormat)
        {
            const size_t nChannels =
                vir::TextureBuffer::internalFormatToBytes.at(faceFormat);
            const size_t nPixels = size_t(faceSize)*faceSize;
            std::vector<unsigned char> rgba(4*nPixels);
            for (size_t p=0; p<nPixels; p++)
            {
                const unsigned char* src = &faceData[i][nChannels*p];
                unsigned char* dst = &rgba[4*p];
                dst[0] = src[0];
                dst[1] = nChannels >= 3 ? src[1] : src[0];
                dst[2] = nChannels >= 3 ? src[2] : src[0];
                dst[3] =
                    nChannels == 2 ? src[1] :
                    nChannels == 4 ? src[3] : 255;
            }
            faceData[i].swap(rgba);
        }
        faceDataPtrs[i] = faceData[i].data();
    }
    bool preserveSettings = native_.valid();
    FilterMode filterModes[2] = {};
    if (preserveSettings)
    {
        filterModes[0] = minFilterMode();
        filterModes[1] = magFilterMode();
    }
    auto native = vir::CubeMapBuffer::create
    (
        faceDataPtrs,
        faceSize,
        faceSize,
        internalFormat
    );
    if (native == nullptr)
        return false;
    native_ = std::move(native);
    // Contents copied from other resources are worth saving by default
    saveContents = true;
    isCreatedFromFaces_ = true;
    sourceFaces_ = faces;
    setThisInClientUniforms();
    if (preserveSettings)
    {
        setMinFilterMode(filterModes[0]);
        setMagFilterMode(filterModes[1]);
    }
    return true;
}

//----------------------------------------------------------------------------//

bool CubemapResource::set(unsigned int faceSize, InternalFormat internalFormat)
{
    const unsigned char* faceData[6] = {};
    auto native = vir::CubeMapBuffer::create
    (
        faceData,
        faceSize,
        faceSize,
        internalFormat
    );
    if (native == nullptr)
        return false;
    native_ = std::move(native);
    setThisInClientUniforms();
    return true;
}

//----------------------------------------------------------------------------//

bool CubemapResource::set
(
    TextureNDResource<vir::CubeMapBuffer>::EditorGuiData& edg
)
{
    auto cedg = (CubemapResource::BlankEditorGuiData*)&edg;
    return this->set((unsigned int)cedg->faceSize, edg.internalFormat);
}

//----------------------------------------------------------------------------//

void CubemapResource::update(const UpdateArgs& args)
{
    if (autoUpdateMipmap)
        native_->updateMipmap(true);
}

//----------------------------------------------------------------------------//

void CubemapResource::saveTo(ObjectIO& io)
{
    io.writeObjectStart(name().c_str());
    io.write("type", Resource::typeToName.at(type_));
    io.write("magFilterMode", (int)magFilterMode());
    io.write("minFilterMode", (int)minFilterMode());
    io.write("autoUpdateMipmap", autoUpdateMipmap);
    io.write("faceSize", native_->width());
    io.write("internalFormat", (int)native_->internalFormat());
    io.write("saveContents", saveContents);
    if (isCreatedFromFaces_)
    {
        // Only to know which faces to pre-select when editing this cubemap
        // after project load
        std::vector<std::string> faceNames(6);
        for (int i=0; i<6; i++)
            if (sourceFaces_[i].valid())
                faceNames[i] = sourceFaces_[i]->name();
        io.write("sourceFaces", faceNames);
    }
    std::vector<unsigned char> fileData;
    if (saveContents && vir::encodeKtx2(*native(), fileData, nullptr))
        io.write("data", (const char*)fileData.data(), fileData.size(), true);
    io.writeObjectEnd();
}

//----------------------------------------------------------------------------//

UPtr<CubemapResource> CubemapResource::loadFrom
(
    const ObjectIO& io,
    const std::vector<UPtr<Resource>>& resources
)
{
    auto resource = UPtr<CubemapResource>(new CubemapResource());
    // Finds the Texture2D faces with the names stored at key
    auto readFaces = [&io, &resources](const char* key)
    {
        auto faceNames = io.read<std::vector<std::string>>(key);
        std::array<WPtr<Texture2DResource>, 6> faces;
        for (int i=0; i<std::min(6, (int)faceNames.size()); i++)
        {
            for (auto& r : resources)
            {
                if
                (
                    r.valid() &&
                    r->name() == faceNames[i] &&
                    r->type() == Resource::Type::Texture2D
                )
                    faces[i] = r.getWeakAs<Texture2DResource>();
            }
        }
        return faces;
    };
    bool isSet = false;
    if (io.hasMember("data"))
    {
        // No copy needed, as set copies the data
        unsigned int dataSize;
        const char* data = io.read("data", false, &dataSize);
        isSet = resource->set((const unsigned char*)data, dataSize);
    }
    // Blank if the contents were not saved or could not be loaded
    if
    (
        !isSet &&
        io.hasMember("faceSize") &&
        io.hasMember("internalFormat")
    )
    {
        isSet = resource->set
        (
            io.read<unsigned int>("faceSize"),
            (InternalFormat)io.read<unsigned int>("internalFormat")
        );
    }
    if (!isSet && io.hasMember("faces")) // Older projects
        isSet = resource->set(readFaces("faces"));
    if (!isSet)
        return vir::nullUniquePtr<CubemapResource>();
    if (io.hasMember("sourceFaces"))
    {
        resource->isCreatedFromFaces_ = true;
        resource->sourceFaces_ = readFaces("sourceFaces");
    }
    // Cubemaps of older projects, built from faces, own their contents now,
    // which are thus saved
    resource->saveContents = io.readOrDefault<bool>("saveContents", true);
    resource->autoUpdateMipmap =
        io.readOrDefault<bool>("autoUpdateMipmap", false);
    resource->setName(io.name());
    resource->setMagFilterMode((FilterMode)io.read<int>("magFilterMode"));
    resource->setMinFilterMode((FilterMode)io.read<int>("minFilterMode"));
    return resource;
}

//----------------------------------------------------------------------------//

void CubemapResource::renderPreview()
{
    static auto* renderer = vir::Renderer::instance();
    bind(0);
    renderer->setBlending(false);
    renderer->submit
    (
        *Preview::quad.get(), 
        Preview::shader.get(),
        preview_.buffer.get()
    );
    renderer->setBlending(true);
    preview_.buffer->unbind();
}

//----------------------------------------------------------------------------//

UPtr<Texture3DResource> Texture3DResource::create(const std::string& filepath)
{
    auto resource = UPtr<Texture3DResource>(new Texture3DResource());
    if (resource->set(filepath))
        return resource;
    return vir::nullUniquePtr<Texture3DResource>();
}

//----------------------------------------------------------------------------//

UPtr<Texture3DResource> Texture3DResource::create
(
    const unsigned char* data,
    unsigned int size
)
{
    auto resource = UPtr<Texture3DResource>(new Texture3DResource());
    if (resource->set(data, size))
        return resource;
    return vir::nullUniquePtr<Texture3DResource>();
}

//----------------------------------------------------------------------------//

UPtr<Texture3DResource> Texture3DResource::create
(
    unsigned int width,
    unsigned int height,
    unsigned int depth,
    InternalFormat internalFormat
)
{
    auto resource = UPtr<Texture3DResource>(new Texture3DResource());
    if (!resource->set(width, height, depth, internalFormat))
        return vir::nullUniquePtr<Texture3DResource>();
    resource->saveContents = false;
    return resource;
}

//----------------------------------------------------------------------------//

Texture3DResource::~Texture3DResource()
{

}

//----------------------------------------------------------------------------//

bool Texture3DResource::set(const std::string& filepath)
{
    auto fileData = Helpers::readFile(filepath);
    return set(fileData.data(), fileData.size());
}

//----------------------------------------------------------------------------//

bool Texture3DResource::set(const unsigned char* data, unsigned int size)
{
    // Currently, only KTX2 data is supported by vir, whose own format is kept
    auto native = vir::TextureBuffer3D::create
    (
        data,
        size,
        InternalFormat::AUTO_NO_RGB
    );
    if (native == nullptr)
        return false;
    native_ = std::move(native);
    // Contents loaded from file data are worth saving by default
    saveContents = true;
    setThisInClientUniforms();
    return true;
}

//----------------------------------------------------------------------------//

bool Texture3DResource::set
(
    unsigned int width,
    unsigned int height, 
    unsigned int depth, 
    InternalFormat internalFormat
)
{
    auto native = vir::TextureBuffer3D::create
    (
        nullptr, 
        width, 
        height, 
        depth, 
        internalFormat
    );
    if (native == nullptr)
        return false;
    native_ = std::move(native);
    setThisInClientUniforms();
    return true;
}

//----------------------------------------------------------------------------//

void Texture3DResource::saveTo(ObjectIO& io)
{
    io.writeObjectStart(name().c_str());
    io.write("type", Resource::typeToName.at(type_));
    io.write("magFilterMode", (int)magFilterMode());
    io.write("minFilterMode", (int)minFilterMode());
    io.write("wrapModes", glm::ivec3((int)wrapMode(0), (int)wrapMode(1), (int)wrapMode(2)));
    io.write("autoUpdateMipmap", autoUpdateMipmap);
    io.write("width", native_->width());
    io.write("height", native_->height());
    io.write("depth", native_->depth());
    io.write("internalFormat", (int)native_->internalFormat());
    io.write("saveContents", saveContents);
    std::vector<unsigned char> fileData;
    if (saveContents && vir::encodeKtx2(*native(), fileData, nullptr))
        io.write("data", (const char*)fileData.data(), fileData.size(), true);
    io.writeObjectEnd();
}

//----------------------------------------------------------------------------//

UPtr<Texture3DResource> Texture3DResource::loadFrom(const ObjectIO& io)
{
    auto resource = UPtr<Texture3DResource>(new Texture3DResource());
    bool hasData = io.hasMember("data");
    bool isSet = false;
    if (hasData)
    {
        // No copy needed, as set copies the data
        unsigned int dataSize;
        const char* data = io.read("data", false, &dataSize);
        isSet = resource->set((const unsigned char*)data, dataSize);
    }
    // Blank if the contents were not saved or could not be loaded
    if
    (
        !isSet &&
        io.hasMember("width") &&
        io.hasMember("height") &&
        io.hasMember("depth") &&
        io.hasMember("internalFormat")
    )
        isSet = resource->set
        (
            io.read<unsigned int>("width"),
            io.read<unsigned int>("height"),
            io.read<unsigned int>("depth"),
            (InternalFormat)io.read<unsigned int>("internalFormat")
        );
    if (!isSet)
        return vir::nullUniquePtr<Texture3DResource>();
    resource->saveContents = io.readOrDefault<bool>("saveContents", hasData);
    resource->setName(io.name());
    resource->setMagFilterMode((FilterMode)io.read<int>("magFilterMode"));
    resource->setMinFilterMode((FilterMode)io.read<int>("minFilterMode"));
    auto wrapModes = io.read<glm::ivec3>("wrapModes");
    resource->setWrapMode(0, (WrapMode)wrapModes[0]);
    resource->setWrapMode(1, (WrapMode)wrapModes[1]);
    resource->setWrapMode(2, (WrapMode)wrapModes[2]);
    resource->autoUpdateMipmap = 
        io.readOrDefault<bool>("autoUpdateMipmap", false);
    return resource;
}

//----------------------------------------------------------------------------//

void Texture3DResource::update(const UpdateArgs& args)
{
    if (autoUpdateMipmap)
        native_->updateMipmap(true);
}

//----------------------------------------------------------------------------//

void Texture3DResource::readData(unsigned char*& data, bool allocate) const
{
    native_->readData(data, allocate);
}

//----------------------------------------------------------------------------//

void Texture3DResource::readData(unsigned int*& data, bool allocate) const
{
    native_->readData(data, allocate);
}

//----------------------------------------------------------------------------//

void Texture3DResource::readData(float*& data, bool allocate) const 
{
    native_->readData(data, allocate);
}

//----------------------------------------------------------------------------//

UPtr<LayerResource> LayerResource::create
(
    WPtr<Layer> layer
)
{
    auto resource = UPtr<LayerResource>(new LayerResource());
    if (resource->set(layer))
        return resource;
    return vir::nullUniquePtr<LayerResource>();
}

//----------------------------------------------------------------------------//

LayerResource::~LayerResource()
{
    if (native_ != nullptr)
    {
        if (textureUnit_ != -1)
            unbind();
        if (imageUnit_ != -1)
            unbindImage();
    }
}

//----------------------------------------------------------------------------//

bool LayerResource::set(WPtr<Layer> layer)
{
    if (!layer.valid() || layer->renderState_.resourceFramebuffer == nullptr)
        return false;
    layer_ = layer;
    native_ = &layer->renderState_.resourceFramebuffer;
    setThisInClientUniforms();
    return true;
}

}

template ShaderThing::TextureNDResource<vir::TextureBuffer2D>::~TextureNDResource();
template ShaderThing::TextureNDResource<vir::TextureBuffer3D>::~TextureNDResource();
template ShaderThing::TextureNDResource<vir::CubeMapBuffer>::~TextureNDResource();