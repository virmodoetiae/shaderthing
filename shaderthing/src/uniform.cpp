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

#include "shaderthing/include/uniform.h"
#include "shaderthing/include/objectio.h"
#include "shaderthing/include/resource.h"

namespace ShaderThing
{

std::string Uniform::supportedTypeNames[15] =
{
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Bool],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Int],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Int2],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Int3],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Int4],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Float],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Float2],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Float3],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Float4],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Sampler2D],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Sampler3D],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::SamplerCube],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Image2D],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::Image3D],
    vir::Shader::uniformTypeToName[vir::Uniform::Type::ImageCube]
};

//----------------------------------------------------------------------------//

const UPtr<Uniform>& Uniform::create(UniformContainer* owner)
{
    auto& u = owner->uniforms.emplace_back(UPtr<Uniform>(new Uniform(owner)));
    owner->uniformBuffer->addUniform(u);
    return u;
}

//----------------------------------------------------------------------------//

void Uniform::loadAllFrom
(
    ObjectIO& io, 
    UniformContainer* owner, 
    UPtrVector<Resource>& resources,
    std::map<Uniform*, std::string>& cache
)
{
    if (!io.hasMember("uniforms"))
        return;
    auto uniformsData = io.readObject("uniforms");
    for(auto uniformName : uniformsData.members())
    {
        auto uniformData = uniformsData.readObject(uniformName);
        auto uniform = Uniform::create(owner).get();
        // Mapping for compatibility with previous version .stf files
        std::string typeName = uniformData.read<std::string>("type");
        if (typeName == "texture2D")
            typeName = "sampler2D";
        else if (typeName == "cubemap")
            typeName = "samplerCube";
        auto type = vir::Shader::uniformNameToType[typeName];
        uniform->isSharedByUser = 
            uniformData.readOrDefault<bool>("shared", false);
        float min = 0., max = 0.;

#define SET_UNIFORM(T, U)                                                      \
    uniform->setValue<T>(uniformData.read<T>("value"), Uniform::Type::U);
#define READ_MIN_MAX                                                           \
    min = uniformData.read<float>("min");                                      \
    max = uniformData.read<float>("max");

        switch (type)
        {
            case vir::Uniform::Type::Bool :
            {
                SET_UNIFORM(bool, Bool)
                uniform->gui.showBounds = false;
                break;
            }
            case vir::Uniform::Type::UInt :
            {
                SET_UNIFORM(unsigned int, UInt)
                READ_MIN_MAX
                break;
            }
            case vir::Uniform::Type::Int :
            {
                SET_UNIFORM(int, Int)
                READ_MIN_MAX
                break;
            }
            case vir::Uniform::Type::Int2 :
            {
                SET_UNIFORM(glm::ivec2, Int2)
                READ_MIN_MAX
                uniform->gui.dragStep = 
                    uniformData.readOrDefault<float>("dragStep", 1.f);
                break;
            }
            case vir::Uniform::Type::Int3 :
            {
                SET_UNIFORM(glm::ivec3, Int3)
                READ_MIN_MAX
                break;
            }
            case vir::Uniform::Type::Int4 :
            {
                SET_UNIFORM(glm::ivec4, Int4)
                READ_MIN_MAX
                break;
            }
            case vir::Uniform::Type::Float :
            {
                SET_UNIFORM(float, Float)
                READ_MIN_MAX
                break;
            }
            case vir::Uniform::Type::Float2 :
            {
                SET_UNIFORM(glm::vec2, Float2)
                READ_MIN_MAX
                uniform->gui.dragStep = 
                    uniformData.readOrDefault<float>("dragStep", 1.f);
                break;
            }
            case vir::Uniform::Type::Float3 :
            {
                SET_UNIFORM(glm::vec3, Float3)
                READ_MIN_MAX
                uniform->gui.usesColorPicker = uniformData.read<bool>(
                    "usesColorPicker");
                uniform->gui.showBounds = !uniform->gui.usesColorPicker;
                break;
            }
            case vir::Uniform::Type::Float4 :
            {
                SET_UNIFORM(glm::vec4, Float4)
                READ_MIN_MAX
                uniform->gui.usesColorPicker = uniformData.read<bool>(
                    "usesColorPicker");
                uniform->gui.showBounds = !uniform->gui.usesColorPicker;
                break;
            }
            case vir::Uniform::Type::Sampler2D :
            case vir::Uniform::Type::Sampler3D :
            case vir::Uniform::Type::SamplerCube :
            case vir::Uniform::Type::Image2D :
            case vir::Uniform::Type::Image3D :
            case vir::Uniform::Type::ImageCube :
            {
                uniform->setType(type);
                uniform->gui.showBounds = false;
                // No value is saved if no resource was assigned
                const char* value = uniformData.read("value", false);
                if (value == nullptr)
                    break;
                std::string resourceName(value);
                bool found = false;
                for (auto& resource : resources)
                {
                    if (resource->name() == resourceName)
                    {
                        uniform->setResourcePtr(resource);
                        found = true;
                        break;
                    }
                }
                if (!found)
                    cache.insert
                    (
                        {uniform, resourceName}
                    );
                break;
            }
            default:
                break;
        }
        uniform->gui.bounds = {min, max};
        uniform->name() = uniformName;
        uniform->updateResourceResolutionUniformName();
    }
}

//----------------------------------------------------------------------------//

Uniform::~Uniform()
{
    if (!isResource())
        return;
    deleteResourceResolutionUniform();
    auto resource = getValuePtr<Resource>();
    if (resource != nullptr && resource->isUsedByUniform(this))
    {
        resource->removeClientUniform(this);
        resource->unbind();
    }
    // The isBeingDestroyed_ flag check is to prevent running std::find on
    // a vector that is actively being destroyed e.g., at program termination
    if (owner_->isBeingDestroyed_ || !owner_->uniformBuffer.valid())
        return;
    auto it = std::find
    (
        owner_->uniforms.begin(), 
        owner_->uniforms.end(), 
        this
    );
    owner_->uniformBuffer->removeUniform(*it);
}

//----------------------------------------------------------------------------//

void Uniform::deleteSelf()
{
    auto it = std::find
    (
        owner_->uniforms.begin(), 
        owner_->uniforms.end(), 
        this
    );
    std::size_t index = std::distance(owner_->uniforms.begin(), it);
    deleteResourceResolutionUniform();
    owner_->uniforms.erase(owner_->uniforms.begin()+index);
}

//----------------------------------------------------------------------------//

void Uniform::deleteResourceResolutionUniform()
{
    // The isBeingDestroyed_ flag check is to prevent running std::find on
    // a vector that is actively being destroyed e.g., at program termination
    if 
    (
        isResource() && resourceResolutionUniform_.valid() && 
        !owner_->isBeingDestroyed_
    ) 
    {
        auto it = std::find
        (
            owner_->uniforms.begin(),
            owner_->uniforms.end(),
            resourceResolutionUniform_
        );
        if (it != owner_->uniforms.end())
        {
            std::size_t index = std::distance(owner_->uniforms.begin(), it);
            owner_->uniforms.erase(owner_->uniforms.begin()+index);
        }
    }
}

//----------------------------------------------------------------------------//

void Uniform::updateResourceResolutionUniformName()
{
    if (!resourceResolutionUniform_.valid())
        return;
    resourceResolutionUniform_->name() =
        name().empty() ? "" : name()+"Resolution";
}

//----------------------------------------------------------------------------//

void Uniform::deleteValue(bool deleteCache)
{
    vir::Uniform::deleteValue(deleteCache);
    deleteResourceResolutionUniform();
}

//----------------------------------------------------------------------------//

void Uniform::saveTo(ObjectIO& io)
{
    if 
    (
        name().size() == 0 || 
        managedType != Uniform::ManagedType::None
    )
        return;

    float& min(gui.bounds.x);
    float& max(gui.bounds.y);
    io.writeObjectStart(name().c_str());
    io.write("type", vir::Shader::uniformTypeToName[type()].c_str());
    io.write("shared", isSharedByUser);

#define WRITE_MIN_MAX       \
    io.write("min", min);   \
    io.write("max", max);

    switch(type())
    {
        case vir::Uniform::Type::Bool :
        {
            io.write("value", getValue<bool>());
            break;
        }
        case vir::Uniform::Type::Int :
        {
            io.write("value", getValue<int>());
            WRITE_MIN_MAX
            break;
        }
        case vir::Uniform::Type::Int2 :
        {
            io.write("value", getValue<glm::ivec2>());
            WRITE_MIN_MAX
            io.write("dragStep", gui.dragStep);
            break;
        }
        case vir::Uniform::Type::Int3 :
        {
            io.write("value", getValue<glm::ivec3>());
            WRITE_MIN_MAX
            break;
        }
        case vir::Uniform::Type::Int4 :
        {
            io.write("value", getValue<glm::ivec4>());
            WRITE_MIN_MAX
            break;
        }
        case vir::Uniform::Type::Float :
        {
            io.write("value", getValue<float>());
            WRITE_MIN_MAX
            break;
        }
        case vir::Uniform::Type::Float2 :
        {
            io.write("value", getValue<glm::vec2>());
            WRITE_MIN_MAX
            io.write("dragStep", gui.dragStep);
            break;
        }
        case vir::Uniform::Type::Float3 :
        {
            io.write("value", getValue<glm::vec3>());
            WRITE_MIN_MAX
            io.write("usesColorPicker", gui.usesColorPicker);
            break;
        }
        case vir::Uniform::Type::Float4 :
        {
            io.write("value", getValue<glm::vec4>());
            WRITE_MIN_MAX
            io.write("usesColorPicker", gui.usesColorPicker);
            break;
        }
        case vir::Uniform::Type::Sampler2D :
        case vir::Uniform::Type::Sampler3D :
        case vir::Uniform::Type::SamplerCube :
        case vir::Uniform::Type::Image2D :
        case vir::Uniform::Type::Image3D :
        case vir::Uniform::Type::ImageCube :
        {
            auto r = getValuePtr<Resource>();
            if (r != nullptr)
                io.write("value", r->name().c_str());
            break;
        }
        default:
            break;
    }
    io.writeObjectEnd();
}

//----------------------------------------------------------------------------//

void Uniform::setType
(
    Type type, 
    uint32_t valueArraySize,
    bool doNotReinitializeIfImageOrSampler,
    bool updateClientBuffers
)
{
    bool typeIsSamplerOrImage2D = 
    (
        this->type() == 
        vir::Uniform::Type::Sampler2D ||
        this->type() == 
        vir::Uniform::Type::Image2D
    );
    bool selectedTypeIsSamplerOrImage2D = 
    (
        type == 
        vir::Uniform::Type::Sampler2D ||
        type == 
        vir::Uniform::Type::Image2D
    );
    bool typeIsSamplerOrImage3D = 
    (
        this->type() == 
        vir::Uniform::Type::Sampler3D ||
        this->type() == 
        vir::Uniform::Type::Image3D
    );
    bool selectedTypeIsSamplerOrImage3D = 
    (
        type == 
        vir::Uniform::Type::Sampler3D ||
        type == 
        vir::Uniform::Type::Image3D
    );
    bool typeIsSamplerOrImageCube = 
    (
        this->type() == 
        vir::Uniform::Type::SamplerCube ||
        this->type() == 
        vir::Uniform::Type::ImageCube
    );
    bool selectedTypeIsSamplerOrImageCube = 
    (
        type == 
        vir::Uniform::Type::SamplerCube ||
        type == 
        vir::Uniform::Type::ImageCube
    );
    // vir::Uniform::setType keeps the resource only when swapping between the
    // sampler and image types of the same kind (or if the type is unchanged)
    bool resourceIsDropped =
        isResource() &&
        !(typeIsSamplerOrImage2D && selectedTypeIsSamplerOrImage2D) &&
        !(typeIsSamplerOrImage3D && selectedTypeIsSamplerOrImage3D) &&
        !(typeIsSamplerOrImageCube && selectedTypeIsSamplerOrImageCube);

    // Else, the resource would still list this uniform among its clients, and
    // e.g., set itself back as its value when reloaded, see
    // Resource::setThisInClientUniforms, even if of an incompatible type
    if (resourceIsDropped)
    {
        auto resource = getValuePtr<Resource>();
        if (resource != nullptr)
            resource->removeClientUniform(this);
    }
    
    vir::Uniform::setType(type, valueArraySize, true, updateClientBuffers);
    gui.showBounds = 
    (
        type != vir::Uniform::Type::Bool &&
        type != vir::Uniform::Type::Sampler2D &&
        type != vir::Uniform::Type::Sampler3D &&
        type != vir::Uniform::Type::SamplerCube &&
        type != vir::Uniform::Type::Image2D &&
        type != vir::Uniform::Type::Image3D &&
        type != vir::Uniform::Type::ImageCube
    );
}

//----------------------------------------------------------------------------//

void Uniform::setType(Type type, bool doNotReinitializeIfImageOrSampler)
{
    setType(type, valueArraySize_, doNotReinitializeIfImageOrSampler, true);
}

//----------------------------------------------------------------------------//

void Uniform::setResourcePtr(Resource* resource)
{
    bool is3D;
    switch(type())
    {
        case vir::Uniform::Type::Sampler2D :
        case vir::Uniform::Type::Image2D :
        case vir::Uniform::Type::SamplerCube :
        case vir::Uniform::Type::ImageCube :
            is3D = false;
            break;
        case vir::Uniform::Type::Sampler3D :
        case vir::Uniform::Type::Image3D :
            is3D = true;
            break;
        default :
            return;
    }

    auto resource0 = getValuePtr<Resource>();
    if (resource0 != nullptr)
        resource0->removeClientUniform(this);

    if (resource == nullptr)
    {
        // Also deletes the resolution uniform, see Uniform::deleteValue
        deleteValue(false);
        return;
    }

    // Not via vir::Uniform::setValuePtr, as its call to Uniform::deleteValue
    // would delete the resolution uniform, which would then be re-created
    // below at the end of the uniform buffer, i.e., in a different place than
    // in the buffer declaration of the shaders compiled so far
    vir::Uniform::deleteValue(false);
    value_ = (void*)resource;
    valueArraySize_ = 1;
    isValueOwner_ = false;

    resource->addClientUniform(this);

    // Also set resolution uniform
    if (!resourceResolutionUniform_.valid())
    {
        create(owner_);
        resourceResolutionUniform_ = owner_->uniforms.back().getWeak();
        resourceResolutionUniform_->managedType = 
            ManagedType::ResourceResolution;
    }
    updateResourceResolutionUniformName();
    if (is3D)
        resourceResolutionUniform_->setValue
        (
            glm::vec3
            (
                resource->width(), 
                resource->height(),
                resource->depth()
            ),
            Type::Float3
        );
    else
        resourceResolutionUniform_->setValue
        (
            glm::vec2
            (
                resource->width(), 
                resource->height()
            ),
            Type::Float2
        );
    // Not done by setValue unless the buffer layout changed, i.e., only when
    // the resolution uniform was just created
    resourceResolutionUniform_->markForSubmissionToAllClientBuffers();
}

//----------------------------------------------------------------------------//

bool Uniform::isResource() const 
{
    switch(type())
    {
        case vir::Uniform::Type::Sampler2D :
        case vir::Uniform::Type::Image2D :
        case vir::Uniform::Type::SamplerCube :
        case vir::Uniform::Type::ImageCube :
        case vir::Uniform::Type::Sampler3D :
        case vir::Uniform::Type::Image3D :
            return true;
        default :
            return false;
    }
}

//----------------------------------------------------------------------------//

void Uniform::setOwner(UniformContainer* owner)
{   
    if (owner == owner_)
        return;
    // Find UPtr of this Uniform in current owner
    auto it = std::find_if
    (
        owner_->uniforms.begin(), 
        owner_->uniforms.end(), 
        [this](const UPtr<Uniform>& u)
        {
            return u == this;
        }
    );
    std::size_t index = std::distance(owner_->uniforms.begin(), it);
    // Move to new owner's uniforms list and remove from old owner's
    auto& thisUPtr = owner->uniforms.emplace_back
    (
        std::move(owner_->uniforms[index])
    );
    owner_->uniforms.erase(owner_->uniforms.begin()+index);
    // Add to new owner's uniform buffer and remove from old owner's
    owner->uniformBuffer->addUniform(thisUPtr);
    owner_->uniformBuffer->removeUniform(thisUPtr);
    // Repeat for managed resourceResolution if applicable
    if (thisUPtr->isResource() && thisUPtr->resourceResolutionUniform_.valid())
        resourceResolutionUniform_->setOwner(owner);
    // Update owner ptr
    owner_ = owner;
}

}
