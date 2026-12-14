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

#include "thirdparty/icons/IconsFontAwesome5.h"
#include "thirdparty/imgui/imgui.h"
#include "thirdparty/stb/stb_image_write.h"

#include "vir/include/vir.h"
#include "vir/include/vgraphics/vmisc/vktx2.h"

#include "shaderthing/include/app.h"
#include "shaderthing/include/filedialog.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/resource.h"
#include "shaderthing/include/statusbar.h"

namespace ShaderThing
{

namespace
{

// Shared by all blank-resource editors
bool renderInternalFormatSelectorGui(InternalFormat& internalFormat)
{
    bool edited = false;
    // RGB formats are not easy to work with due to memory-alignment
    // limitations so they are omitted
    static constexpr InternalFormat supportedFormats[] =
    {
        InternalFormat::R_UNI_8,
        InternalFormat::R_UI_32,
        InternalFormat::R_SF_32,
        InternalFormat::RG_UNI_8,
        InternalFormat::RG_UI_32,
        InternalFormat::RG_SF_32,
        InternalFormat::RGBA_UNI_8,
        InternalFormat::RGBA_UI_32,
        InternalFormat::RGBA_SF_32
    };
    const auto& names = vir::TextureBuffer2D::internalFormatToName;
    if
    (
        ImGui::BeginCombo
        (
            "##tndrFormat",
            names.at(internalFormat).c_str()
        )
    )
    {
        for (auto format : supportedFormats)
            if
            (
                ImGui::Selectable
                (
                    names.at(format).c_str(),
                    format == internalFormat
                )
            )
            {
                internalFormat = format;
                edited = true;
            }
        ImGui::EndCombo();
    }
    return edited;
}

// Shared by all resources whose contents can be saved or not
void renderSaveContentsGui(bool& saveContents)
{
    ImGui::Text("Save contents       ");
    ImGui::SameLine();
    ImGui::Checkbox("##saveContents", &saveContents);
    if
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) &&
        ImGui::BeginTooltip()
    )
    {
        ImGui::Text(
R"(If checked, the current contents of this resource,
including any changes made to them by shaders (e.g.,
via imageStore), are saved in the project file.
Otherwise, only its resolution, format and settings
are saved, and it is blank when the project is loaded)");
        ImGui::EndTooltip();
    }
}

}

void Resource::renderActionsButtonGui
(
    UPtrVector<Resource>& resources,
    const std::function<bool(const std::string&)>& isNameInUse,
    DeferredActionBuffer& dab
)
{
    if (ImGui::Button(ICON_FA_COG, ImVec2(-1,0)))
        ImGui::OpenPopup("##resourceSettings");
    if
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) &&
        ImGui::BeginTooltip()
    )
    {
        ImGui::Text("Settings");
        ImGui::EndTooltip();
    }
    if (ImGui::BeginPopup("##resourceSettings"))
    {
        renderSettingsGui(resources, isNameInUse, dab);
        ImGui::EndPopup();
    }
}

//----------------------------------------------------------------------------//

void Resource::renderSettingsGui
(
    const UPtrVector<Resource>& resources,
    const std::function<bool(const std::string&)>& isNameInUse,
    DeferredActionBuffer& dab
)
{
    auto size = ImVec2(15*ImGui::GetFontSize(), 0);

    // Settings stored in the templated base classes of the resource types
    bool* saveContents = nullptr;
    bool* autoUpdateMipmap = nullptr;
    switch (type_)
    {
        case Resource::Type::Texture2D :
        {
            auto texture = (Texture2DResource*)this;
            saveContents = &texture->saveContents;
            autoUpdateMipmap = &texture->autoUpdateMipmap;
            break;
        }
        case Resource::Type::Texture3D :
        {
            auto texture = (Texture3DResource*)this;
            saveContents = &texture->saveContents;
            autoUpdateMipmap = &texture->autoUpdateMipmap;
            break;
        }
        case Resource::Type::Cubemap :
        {
            auto cubemap = (CubemapResource*)this;
            saveContents = &cubemap->saveContents;
            autoUpdateMipmap = &cubemap->autoUpdateMipmap;
            break;
        }
        case Resource::Type::AnimatedTexture2D :
        {
            auto animation = (AnimatedTexture2DResource*)this;
            autoUpdateMipmap = &animation->autoUpdateMipmap;
            break;
        }
        default :
            break;
    }

    // Sampling ----------------------------------------------------------------

    ImGui::SeparatorText("Sampling");
    // Cubemaps are sampled by direction, so wrap modes are not exposed
    int nWrapModes =
        type_ == Resource::Type::Cubemap ? 0 :
        type_ == Resource::Type::Texture3D ? 3 : 2;
    static const char* wrapModeLabels[3] =
    {
        "Texture wrap mode H ",
        "Texture wrap mode V ",
        "Texture wrap mode D "
    };
    for (int i=0; i<nWrapModes; i++)
    {
        ImGui::PushID(i);
        ImGui::TextUnformatted(wrapModeLabels[i]);
        ImGui::SameLine();
        ImGui::PushItemWidth(-1);
        if
        (
            ImGui::BeginCombo
            (
                "##bufferWrapModeCombo",
                vir::TextureBuffer::wrapModeToName.at(wrapMode(i)).c_str()
            )
        )
        {
            for (auto e:vir::TextureBuffer::wrapModeToName)
                if (ImGui::Selectable(e.second.c_str()))
                    setWrapMode(i, e.first);
            ImGui::EndCombo();
        }
        ImGui::PopItemWidth();
        ImGui::PopID();
    }
    ImGui::Text("Texture mag. filter ");
    ImGui::SameLine();
    ImGui::PushItemWidth(-1);
    if
    (
        ImGui::BeginCombo
        (
            "##bufferMagModeCombo",
            vir::TextureBuffer::filterModeToName.at(magFilterMode()).c_str()
        )
    )
    {
        for (auto e : vir::TextureBuffer::filterModeToName)
        {
            // Mipmap filters are for min only,
            // no effect on mag, hence they
            // are skipped here
            if
            (
                e.first !=
                vir::TextureBuffer::FilterMode::Nearest &&
                e.first !=
                vir::TextureBuffer::FilterMode::Linear
            )
                continue;
            // Integer textures can only be sampled with Nearest filters
            if
            (
                isInternalFormatUnsigned() &&
                e.first != FilterMode::Nearest
            )
                continue;
            if (ImGui::Selectable(e.second.c_str()))
                setMagFilterMode(e.first);
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();
    ImGui::Text("Texture min. filter ");
    ImGui::SameLine();
    ImGui::PushItemWidth(-1);
    if
    (
        ImGui::BeginCombo
        (
            "##bufferMinModeCombo",
            vir::TextureBuffer::filterModeToName.at(minFilterMode()).c_str()
        )
    )
    {
        for (auto e : vir::TextureBuffer::filterModeToName)
        {
            if
            (
                isInternalFormatUnsigned() &&
                e.first != FilterMode::Nearest
            )
                continue;
            if (ImGui::Selectable(e.second.c_str()))
                setMinFilterMode(e.first);
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();
    bool usesMipmap =
        minFilterMode() != FilterMode::Nearest &&
        minFilterMode() != FilterMode::Linear;
    if (usesMipmap && autoUpdateMipmap != nullptr)
    {
        ImGui::Text("Auto mipmap update  ");
        ImGui::SameLine();
        ImGui::Checkbox("##autoMipmapUpdate", autoUpdateMipmap);
        // No manual mipmap update button for animation-type resources
        // because it just does not make much sense (also, the way it's
        // currently implemented in vir, it only updates the current
        // animation frame)
        if
        (
            type_ != Resource::Type::AnimatedTexture2D &&
            !(*autoUpdateMipmap) &&
            ImGui::Button("Update mipmap", ImVec2(-1, 0))
        )
            updateMipmap();
    }

    // Animation ---------------------------------------------------------------

    if (type_ == Resource::Type::AnimatedTexture2D)
    {
        ImGui::SeparatorText("Animation");
        auto animation =
            (AnimatedTexture2DResource*)this;
        auto nativeAnimation = animation->native();
        unsigned int frameIndex = nativeAnimation->frameIndex();
        unsigned int nFrames = nativeAnimation->nFrames();
        ImGui::Text("Animation frame     ");
        ImGui::SameLine();
        ImGui::BeginDisabled();
        ImGui::Button
        (
            std::to_string(frameIndex+1).c_str(),
            ImVec2(size.x/3.25, 0)
        );
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::Text("/ %d", nFrames);
        ImGui::Text("Animation timing    ");
        ImGui::SameLine();
        if
        (
            ImGui::Button
            (
                animation->isAnimationBoundToGlobalTime ?
                "Bound to iTime" :
                "Manual control",
                size
            )
        )
        {
            animation->isAnimationBoundToGlobalTime =
                !animation->isAnimationBoundToGlobalTime;
        }
        if (animation->isAnimationBoundToGlobalTime)
            ImGui::BeginDisabled();
        ImGui::Text("Animation controls  ");
        ImGui::SameLine();
        if
        (
            ImGui::Button
            (
                ICON_FA_STEP_BACKWARD,
                ImVec2(size.x/3.25, 0)
            )
        )
            nativeAnimation->previousFrame(); // Step backwards
        ImGui::SameLine();
        if
        (
            ImGui::Button
            (
                animation->isAnimationPaused ?
                ICON_FA_PLAY :
                ICON_FA_PAUSE,
                ImVec2(size.x/3.25, 0)
            )
        )
            animation->isAnimationPaused =
                !animation->isAnimationPaused;
        ImGui::SameLine();
        if
        (
            ImGui::Button
            (
                ICON_FA_STEP_FORWARD,
                ImVec2(-1, 0)
            )
        )
            nativeAnimation->nextFrame();
        if (animation->isAnimationBoundToGlobalTime)
            ImGui::EndDisabled();
        ImGui::Text("Animation FPS       ");
        ImGui::SameLine();
        float fps(nativeAnimation->fps());
        ImGui::PushItemWidth(size.x);
        if
        (
            ImGui::DragFloat
            (
                "##animationFpsDragFloat",
                &fps,
                0.1f,
                0.1f,
                160.0f,
                "%.1f"
            )
        )
        {
            fps = std::min(std::max(0.1f, fps), 1000.f);
            nativeAnimation->setFps(fps);
        }
        ImGui::Text("Animation duration  ");
        ImGui::SameLine();
        float duration(nativeAnimation->duration());
        if
        (
            ImGui::DragFloat
            (
                "##animationDurationDragFloat",
                &duration,
                0.1f,
                nFrames/1000.0f,
                nFrames/.1f,
                "%.3f"
            )
        )
        {
            fps = nFrames/duration;
            nativeAnimation->setFps(fps);
        }
        ImGui::PopItemWidth();
    }

    // Size & format -----------------------------------------------------------

    switch (type_)
    {
        case Resource::Type::Texture2D :
        {
            ImGui::SeparatorText("Size & format");
            auto texture = (Texture2DResource*)this;
            // Locked while used by other resources (i.e., animations), which
            // hold pointers to the native texture
            bool disabled = texture->clientResources().size() > 0;
            if (disabled)
                ImGui::BeginDisabled();
            texture->renderResizeOrReformatGui();
            if (disabled)
                ImGui::EndDisabled();
            break;
        }
        case Resource::Type::Texture3D :
            ImGui::SeparatorText("Size & format");
            ((Texture3DResource*)this)->renderResizeOrReformatGui();
            break;
        case Resource::Type::Cubemap :
            ImGui::SeparatorText("Size & format");
            ((CubemapResource*)this)->renderResizeOrReformatGui();
            break;
        default :
            break;
    }

    // Contents ----------------------------------------------------------------

    ImGui::SeparatorText("Contents");
    if (saveContents != nullptr)
        renderSaveContentsGui(*saveContents);
    renderReplaceButtonGui(resources, isNameInUse, dab);
    if (type_ == Resource::Type::Texture2D)
    {
        auto texture = (Texture2DResource*)this;
        if (ImGui::Button("Export", {-1, 0}))
        {
            if
            (
                FileDialog::instance().runSaveFileDialog
                (
                    "Save image to",
                    {
                        "Image files (.png,.jpg,.jpeg,.bmp,.ktx2)",
                        "*.png *.jpg *.jpeg *.bmp *.ktx2"
                    }
                )
            )
            {
                dab.add
                (
                    [texture]()
                    {
                        if (!FileDialog::instance().hasSelection()) // Cancelled
                            return;
                        auto filepath =
                            FileDialog::instance().selection().front();
                        auto extension = Helpers::fileExtension(filepath);
                        if (extension == ".ktx2")
                        {
                            auto fileData = std::vector<unsigned char>();
                            std::string error;
                            vir::encodeKtx2
                            (
                                *texture->native(),
                                fileData,
                                &error
                            );
                            Helpers::writeFile(filepath, fileData);
                            return;
                        }
                        // Else can be managed via stbi. The data read back has
                        // the texture's own number of channels (1, 2 or 4)
                        unsigned char* data;
                        texture->native()->readData(data, true);
                        const int nChannels = int(texture->nChannels());
                        stbi_flip_vertically_on_write(true);
                        stbi_write_png_compression_level = 9;
                        if (extension == ".png")
                        {
                            stbi_write_png
                            (
                                filepath.c_str(),
                                texture->width(),
                                texture->height(),
                                nChannels,
                                (const void*)data,
                                nChannels * texture->width()
                            );
                        }
                        else if (extension == ".jpg" or extension == ".jpeg")
                        {
                            stbi_write_jpg
                            (
                                filepath.c_str(),
                                texture->width(),
                                texture->height(),
                                nChannels,
                                (const void*)data,
                                100
                            );
                        }
                        else if (extension == ".bmp")
                        {
                            stbi_write_bmp
                            (
                                filepath.c_str(),
                                texture->width(),
                                texture->height(),
                                nChannels,
                                (const void*)data
                            );
                        }
                        delete[] data;
                    },
                    [](){return FileDialog::instance().isDone();}
                );
            }
        }
    }
    else if (type_ == Resource::Type::AnimatedTexture2D)
    {
        // Only animations loaded from GIF files can be exported, as the data
        // of said files is written as-is
        auto animation = (AnimatedTexture2DResource*)this;
        bool disabled = animation->initialData().empty();
        ImGui::BeginDisabled(disabled);
        if (ImGui::Button("Export", {-1, 0}))
        {
            if
            (
                FileDialog::instance().runSaveFileDialog
                (
                    "Save animation to",
                    {"GIF files (.gif)", "*.gif"}
                )
            )
            {
                dab.add
                (
                    [animation]()
                    {
                        if (!FileDialog::instance().hasSelection()) // Cancelled
                            return;
                        auto filepath =
                            FileDialog::instance().selection().front();
                        const auto& data = animation->initialData();
                        if (!Helpers::writeFile(filepath, data))
                            StatusBar::queueTemporaryMessage
                            (
                                "Could not write '"+filepath+"'"
                            );
                    },
                    [](){return FileDialog::instance().isDone();}
                );
            }
        }
        ImGui::EndDisabled();
        if
        (
            disabled &&
            ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) &&
            ImGui::BeginTooltip()
        )
        {
            ImGui::Text
            (
                "Only animations loaded from GIF files can be exported"
            );
            ImGui::EndTooltip();
        }
    }
}

//----------------------------------------------------------------------------//

void LayerResource::renderSettingsGui
(
    const UPtrVector<Resource>& resources,
    const std::function<bool(const std::string&)>& isNameInUse,
    DeferredActionBuffer& dab
)
{
    layer_->renderFramebufferSettingsGui();
}

//----------------------------------------------------------------------------//

template<typename T>
bool TextureNDResource<T>::EditorGuiData::renderInternalFormatSelectorGui()
{
    return ShaderThing::renderInternalFormatSelectorGui(internalFormat);
}

//----------------------------------------------------------------------------//

template<typename T>
bool TextureNDResource<T>::renderEditorGui(EditorGuiData& egd, int labelWidth)
{
    bool edited = false;
    ImGui::Text("%-*s", labelWidth, "Resolution");
    ImGui::SameLine();
    edited = egd.renderResolutionEditorGui();
    ImGui::Text("%-*s", labelWidth, "Format");
    ImGui::SameLine();
    edited = egd.renderInternalFormatSelectorGui();
    return edited;
}

//----------------------------------------------------------------------------//

template<typename T>
void TextureNDResource<T>::renderResizeOrReformatGui()
{
    if (ImGui::IsWindowAppearing())
        edg_.reset(*this);
    renderEditorGui(edg_, 20);
    ImGui::AlignTextToFramePadding();
    ImGui::Text("VRAM footprint ≤    ");
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip
        (
R"(Estimated VRAM occupied by this texture, 
including mipmaps. The actual footprint 
may differ, e.g., RGB formats are often 
stored as RGBA by the GPU driver, while 
mipmaps may not have been generated yet)"
        );
    ImGui::SameLine();
    double footprint = this->maxMemoryFootprint();
    auto uom = Helpers::autoRescaleMemoryValue(footprint);
    ImGui::Text("%.1f %s", footprint, uom);
    bool unedited = edg_.isUnedited(*this);
    ImGui::BeginDisabled(unedited);
    if (ImGui::Button("Resize/reformat", ImVec2(-1, 0)))
    {
        auto wrapMode0 = this->wrapMode(0);
        auto wrapMode1 = this->wrapMode(1);
        auto wrapMode2 = this->wrapMode(2);
        auto minFilterMode = this->minFilterMode();
        auto magFilterMode = this->magFilterMode();
        // Any shader recompilation required by a change of internal format
        // is requested by set itself
        this->set(edg_);
        this->setWrapMode(0, wrapMode0);
        this->setWrapMode(1, wrapMode1);
        this->setWrapMode(2, wrapMode2);
        this->setMinFilterMode(minFilterMode);
        this->setMagFilterMode(magFilterMode);
        edg_.reset(*this);
    }
    if (!unedited and ImGui::IsItemHovered() && ImGui::BeginTooltip())
    {
        ImGui::Text
        (
R"(Resizing/reformatting erases contents 
as a side effect, proceed with care!)"
        );
        ImGui::EndTooltip();
    }
    if (!unedited)
        Helpers::renderTextureMemoryEstimateGui
        (
            edg_.nPixels(), 
            edg_.internalFormat, 
            !std::is_same<T, vir::TextureBuffer3D>::value
        );
    ImGui::EndDisabled();
}

//----------------------------------------------------------------------------//

void Texture2DResource::renderReplaceButtonGui
(
    const UPtrVector<Resource>& resources, 
    const std::function<bool(const std::string&)>& isNameInUse,
    DeferredActionBuffer& dab
)
{
    if (clientResources_.size() > 0)
        ImGui::BeginDisabled();
    if (ImGui::Button("Reload from file", {-1, 0}))
    {
        if
        (
            FileDialog::instance().runOpenFileDialog
            (
                "Select an image",
                {
                    "Image files (.png,.jpg,.jpeg,.bmp,.tga,.hdr,.ktx2)",
                    "*.png *.jpg *.jpeg *.bmp *.tga *.hdr *.ktx2"
                },
                "."
            )
        )
        {
            dab.add
            (
                [this, isNameInUse]()
                {
                    if (!FileDialog::instance().hasSelection()) // Cancelled
                        return;
                    auto filepath =
                        FileDialog::instance().selection().front();
                    if (!set(filepath))
                        return;
                    std::string name = Helpers::filename(filepath);
                    Helpers::enforceUniqueName(name, isNameInUse);
                    setName(name);
                },
                []() -> bool
                {
                    return FileDialog::instance().isDone();
                }
            );
        }
    }
    if (clientResources_.size() > 0)
    {
        ImGui::EndDisabled();
        renderClientResourceLock();
    }
}

//----------------------------------------------------------------------------//

void Texture2DResource::renderClientResourceLock()
{
    if 
    (
        ImGui::IsItemHovered
        (
            ImGuiHoveredFlags_AllowWhenDisabled
        ) && ImGui::BeginTooltip()
    )
    {
        std::string hoverText = 
"This texture is in use by the following resources:\n";
        for (int i=0; i<(int)clientResources_.size(); i++)
        {
            hoverText += 
                "  "+std::to_string(i+1)+") "+
                clientResources_[i]->name()+"\n";
        }
        hoverText += 
"To delete or replace this texture, first delete \n"
"or update the resources which use it";
        ImGui::Text(hoverText.c_str());
        ImGui::EndTooltip();
    }
}

//----------------------------------------------------------------------------//

void Texture2DResource::EditorGuiData::reset
(
    TextureNDResource<vir::TextureBuffer2D>& ref
)
{
    resolution = {ref.width(), ref.height()};
    internalFormat = ref.internalFormat();
}

//----------------------------------------------------------------------------//

bool Texture2DResource::EditorGuiData::isUnedited
(
    TextureNDResource<vir::TextureBuffer2D>& ref
)
{
    return resolution == glm::ivec2{ref.width(), ref.height()} && 
        internalFormat == ref.internalFormat();
}

//----------------------------------------------------------------------------//

bool Texture2DResource::EditorGuiData::renderResolutionEditorGui(int maxSize)
{
    bool modified = false;
    if (ImGui::InputInt2("##t2drResolution", glm::value_ptr(resolution)))
    {
        resolution = glm::clamp(resolution, 1, maxSize);
        modified = true;
    }
    return modified;
}

//----------------------------------------------------------------------------//

bool Texture2DResource::set
(
    TextureNDResource<vir::TextureBuffer2D>::EditorGuiData& edg
)
{
    auto cedg = (Texture2DResource::EditorGuiData*)&edg;
    return this->set
    (
        cedg->resolution.x, cedg->resolution.y, edg.internalFormat
    );
}

//----------------------------------------------------------------------------//

bool Texture2DResource::renderEditorButtonGui
(
    EditorGuiData& egd, 
    const UPtrVector<Resource>& resources,
    const std::string& label
)
{
    bool result = false;
    ImGui::Text(
R"(Create a blank texture, useful for e.g., 
shader data storage via imageLoad and
imageStore operations. By default, data
written to these textures is not saved 
within the project (see the "Save 
contents" option in their settings))");
    ImGui::Separator();
    Texture2DResource::renderEditorGui(egd, 11);
    if (ImGui::Button(label.c_str(), ImVec2(-1, 0)))
    {
        result = true;
    }
    Helpers::renderTextureMemoryEstimateGui
    (
        egd.nPixels(),
        egd.internalFormat,
        true
    );
    return result;
}

//----------------------------------------------------------------------------//

bool AnimatedTexture2DResource::renderEditorButtonGui
(
    EditorGuiData& egd, 
    const UPtrVector<Resource>& resources,
    const std::string& label
)
{
    bool buttonPressed = false;
    ImGui::SeparatorText("Animation frames");
    int nFrames = egd.unmanagedFrames.size();
    if (egd.frameResolution == glm::uvec2{0u, 0u} && nFrames == 1)
        egd.frameResolution = 
        {
            egd.unmanagedFrames[0]->width(),
            egd.unmanagedFrames[0]->height()
        };
    static bool reordered(false);
    int iFrameToBeDeleted = -1;
    auto renumber = [&egd]()
    {
        for (size_t k = 0; k < egd.unmanagedFrames.size(); k++)
            egd.orderedUnmanagedFrameNames[k] =
                std::to_string(k+1) + " - " + egd.unmanagedFrames[k]->name();
    };
    ImGui::BeginChild
    (
        "##framesChild", 
        ImVec2
        (
            ImGui::GetContentRegionAvail().x, 
            std::min
            (
                (float)std::max(nFrames, 1), 
                15.f
            )*
            ImGui::GetTextLineHeightWithSpacing()
        ), 
        false
    );
    for (int i=0; i<nFrames; i++)
    {
        ImGui::PushID(i);
        if (ImGui::SmallButton(ICON_FA_TRASH))
            iFrameToBeDeleted = i;
        ImGui::PopID();
        ImGui::SameLine();
        ImGui::Selectable
        (
            egd.orderedUnmanagedFrameNames[i].c_str(),
            false,
            ImGuiSelectableFlags_NoAutoClosePopups
        );
        if (ImGui::IsItemActive())
        {
            float mouseY = ImGui::GetMousePos().y;
            int dir =
                mouseY < ImGui::GetItemRectMin().y ? -1 :
                mouseY > ImGui::GetItemRectMax().y ? +1 : 0;
            int j = i + dir;
            if (dir != 0 && j >= 0 && j < nFrames)
            {
                std::swap(egd.unmanagedFrames[i], egd.unmanagedFrames[j]);
                std::swap
                (
                    egd.orderedUnmanagedFrameNames[i],
                    egd.orderedUnmanagedFrameNames[j]
                );
                reordered = true;
            }
        }
    }
    if (reordered && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        renumber();
        reordered = false;
    }
    ImGui::EndChild();
    if (iFrameToBeDeleted != -1)
    {
        egd.unmanagedFrames.erase
        (
            egd.unmanagedFrames.begin() + iFrameToBeDeleted
        );
        egd.orderedUnmanagedFrameNames.erase
        (
            egd.orderedUnmanagedFrameNames.begin() + iFrameToBeDeleted
        );
        renumber();
    }
    if
    (
        ImGui::BeginCombo
        (
            "##addAnimationFrameCombo",
            "Select frame to add"
        )
    )
    {
        // All frames must share the same internal format (vir refuses to
        // build an animation otherwise), set by the first frame
        const Texture2DResource* firstFrame =
            egd.unmanagedFrames.empty() ?
            nullptr : egd.unmanagedFrames[0].get();
        for (auto& r : resources)
        {
            if
            (
                r->type() != Resource::Type::Texture2D ||
                (
                    egd.frameResolution.x * egd.frameResolution.y > 0 &&
                    (
                        r->width() != egd.frameResolution.x ||
                        r->height() != egd.frameResolution.y
                    )
                ) ||
                (
                    firstFrame != nullptr &&
                    r->internalFormat() != firstFrame->internalFormat()
                )
            )
                continue;
            if (ImGui::Selectable(r->name().c_str()))
            {
                egd.unmanagedFrames.emplace_back
                (
                    r.dynamicDowncastTo<Texture2DResource>().getWeak())
                ;
                egd.orderedUnmanagedFrameNames.emplace_back
                (
                    std::to_string(egd.unmanagedFrames.size()) +
                    " - " + r->name()
                );
            }
        }
        ImGui::EndCombo();
    }
    if (nFrames == 0)
        ImGui::BeginDisabled();
    if (ImGui::Button(label.c_str(), ImVec2(-1,0)))
        buttonPressed = true;
    if (nFrames == 0)
        ImGui::EndDisabled();

    return buttonPressed;
}

//----------------------------------------------------------------------------//

void AnimatedTexture2DResource::renderReplaceButtonGui
(
    const UPtrVector<Resource>& resources, 
    const std::function<bool(const std::string&)>& isNameInUse,
    DeferredActionBuffer& dab
)
{
    if (ImGui::Button("Reload from file", ImVec2(-1, 0)))
    {
        if
        (
            FileDialog::instance().runOpenFileDialog
            (
                "Select a GIF",
                {
                    "GIF files (.gif)",
                    "*.gif"
                },
                "."
            )
        )
        {
            dab.add
            (
                [this, isNameInUse]()
                {
                    if (!FileDialog::instance().hasSelection()) // Cancelled
                        return;
                    auto filepath =
                        FileDialog::instance().selection().front();
                    if (!set(filepath))
                        return;
                    std::string name = Helpers::filename(filepath);
                    Helpers::enforceUniqueName(name, isNameInUse);
                    setName(name);
                },
                []() -> bool
                {
                    return FileDialog::instance().isDone();
                }
            );
        }
    }
    // If this animation was created from Texture2D frames, these are
    // pre-selected in the editor, otherwise new ones have to be selected from
    // scratch
    if (ImGui::Button("Reload from resources", ImVec2(-1, 0)))
    {
        ImGui::OpenPopup("##editAnimationPopup");
        editorGuiData_.frameResolution = {0u, 0u};
        editorGuiData_.unmanagedFrames = unmanagedFrames_;
        int nFrames = unmanagedFrames_.size();
        editorGuiData_.orderedUnmanagedFrameNames.resize(nFrames);
        for (int i=0; i<nFrames; i++)
            editorGuiData_.orderedUnmanagedFrameNames[i] =
                std::to_string(i+1) + " - " +
                unmanagedFrames_[i]->name();
    }
    if (ImGui::BeginPopup("##editAnimationPopup"))
    {
        if
        (
            renderEditorButtonGui
            (
                editorGuiData_,
                resources,
                "Reload from resources"
            )
        )
        {
            dab.add
            (
                [this, &resources]()
                {
                    set(editorGuiData_.unmanagedFrames);
                    editorGuiData_.unmanagedFrames.clear();
                    editorGuiData_.orderedUnmanagedFrameNames.clear();
                }
            );
        }
        ImGui::EndPopup();
    }
}

//----------------------------------------------------------------------------//

bool CubemapResource::renderEditorButtonGui
(
    EditorGuiData& egd, 
    const UPtrVector<Resource>& resources,
    const std::string& label
)
{
    static std::string labels[6] = 
    {
        "X+  ", "X-  ", "Y+  ", "Y-  ", "Z+  ", "Z-  "
    };
    int textureResourcei(0);
    int nSelectedTextureResources(0);
    for (int i=0; i<6; i++)
    {
        if (egd.selectedTextureResources[i] != nullptr)
        {
            nSelectedTextureResources++;
            textureResourcei = i;
        }
    }
    bool buttonPressed = false;
    bool validFaces = true;
    float buttonSize(ImGui::GetFontSize()*15.0);
    for (int i=0; i<6; i++)
    {
        ImGui::Text(labels[i].c_str());
        ImGui::SameLine();
        std::string selectedTextureResourceName = 
            egd.selectedTextureResources[i] != nullptr ?
            egd.selectedTextureResources[i]->name() : "";
        ImGui::PushItemWidth(-1);
        std::string comboi = 
            "##cubeMapFaceResourceSelector"+std::to_string(i);
        if
        (
            ImGui::BeginCombo
            (
                comboi.c_str(),
                selectedTextureResourceName.c_str()
            )
        )
        {
            // All faces must share the same internal format, set by any other
            // selected face
            const Texture2DResource* otherFace = nullptr;
            for (int k=0; k<6; k++)
            {
                if (k != i && egd.selectedTextureResources[k].valid())
                {
                    otherFace = egd.selectedTextureResources[k].get();
                    break;
                }
            }
            for(int j=0; j<(int)resources.size()+1 ;j++)
            {
                if (j==0)
                {
                    if (ImGui::Selectable("-"))
                    {
                        egd.selectedTextureResources[i] = 
                            WPtr<Texture2DResource>();
                        if (nSelectedTextureResources == 1)
                        {
                            egd.faceResolution = {0, 0};
                        }
                    }
                    continue;
                }
                else if (resources[j-1]->type() != Resource::Type::Texture2D)
                    continue;
                auto r = 
                    resources[j-1].dynamicDowncastTo<Texture2DResource>()
                    .getWeak();
                if 
                (
                    !vir::CubeMapBuffer::validFace(r->native())
                )
                    continue;
                if 
                (
                    egd.faceResolution.x != 0 && 
                    egd.faceResolution.y != 0 && 
                    (
                        r->width() != egd.faceResolution.x || 
                        r->height() != egd.faceResolution.y
                    ) &&
                    !(
                        nSelectedTextureResources == 1 &&
                        i == textureResourcei
                    )
                )
                    continue;
                if
                (
                    otherFace != nullptr &&
                    r->internalFormat() != otherFace->internalFormat()
                )
                    continue;
                if (ImGui::Selectable(r->name().c_str()))
                {
                    egd.selectedTextureResources[i] = r;
                    egd.faceResolution = {r->width(), r->height()};
                }
            }
            ImGui::EndCombo();
        }
        ImGui::PopItemWidth();
        if (egd.selectedTextureResources[i] == nullptr)
            validFaces = false;
    }
    if (!validFaces)
    {
        
        ImGui::BeginDisabled();
        ImGui::Button(label.c_str(), ImVec2(buttonSize, 0));
        ImGui::EndDisabled();
        if 
        (
            ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && 
            ImGui::BeginTooltip()
        )
        {
            ImGui::Text(
R"(To generate a cube map, select a texture from the 
loaded Texture2D resources for each of the 6 faces 
of the cubemap. Said resources need to: 
    1) have a square aspect ratio; 
    2) have the same resolution; 
    3) have a resoluton which is a power of 2;
    4) have the same format.
The available textures are automatically filtered
among those loaded in the resource manager. Their
current contents are copied to the cubemap.)");
            ImGui::EndTooltip();
        }
    }
    else if (ImGui::Button(label.c_str(), ImVec2(buttonSize, 0)))
    {
        buttonPressed = true;
    }
    return buttonPressed;
}

//----------------------------------------------------------------------------//

bool CubemapResource::renderEditorButtonGui
(
    BlankEditorGuiData& egd,
    const UPtrVector<Resource>& resources,
    const std::string& label
)
{
    bool result = false;
    ImGui::Text(
R"(Create a blank cubemap, useful for e.g.,
shader data storage via imageLoad and
imageStore operations. By default, data
written to these cubemaps is not saved
within the project (see the "Save
contents" option in their settings))");
    ImGui::Separator();
    CubemapResource::renderEditorGui(egd, 11);
    if (ImGui::Button(label.c_str(), ImVec2(-1, 0)))
        result = true;
    Helpers::renderTextureMemoryEstimateGui
    (
        egd.nPixels(),
        egd.internalFormat,
        true
    );
    return result;
}

//----------------------------------------------------------------------------//

void CubemapResource::BlankEditorGuiData::reset
(
    TextureNDResource<vir::CubeMapBuffer>& ref
)
{
    faceSize = ref.width();
    internalFormat = ref.internalFormat();
}

//----------------------------------------------------------------------------//

bool CubemapResource::BlankEditorGuiData::isUnedited
(
    TextureNDResource<vir::CubeMapBuffer>& ref
)
{
    return faceSize == (int)ref.width() &&
        internalFormat == ref.internalFormat();
}

//----------------------------------------------------------------------------//

bool CubemapResource::BlankEditorGuiData::renderResolutionEditorGui
(
    int maxSize
)
{
    bool modified = false;
    if (ImGui::InputInt("##cmrFaceSize", &faceSize))
    {
        faceSize = glm::clamp(faceSize, 1, maxSize);
        modified = true;
    }
    if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
    {
        ImGui::Text("Side size of each of the 6 square faces");
        ImGui::EndTooltip();
    }
    return modified;
}

//----------------------------------------------------------------------------//

void CubemapResource::renderReplaceButtonGui
(
    const UPtrVector<Resource>& resources,
    const std::function<bool(const std::string&)>& isNameInUse,
    DeferredActionBuffer& dab
)
{
    if (ImGui::Button("Reload from file", ImVec2(-1, 0)))
    {
        if
        (
            FileDialog::instance().runOpenFileDialog
            (
                "Select an unfolded cube (4:3), panorama (2:1) or KTX2 image",
                {
                    "Image files (.png,.jpg,.jpeg,.bmp,.tga,.hdr,.ktx2)",
                    "*.png *.jpg *.jpeg *.bmp *.tga *.hdr *.ktx2"
                },
                "."
            )
        )
        {
            dab.add
            (
                [this, isNameInUse]()
                {
                    if (!FileDialog::instance().hasSelection()) // Cancelled
                        return;
                    auto filepath =
                        FileDialog::instance().selection().front();
                    if (!set(filepath))
                        return;
                    std::string name = Helpers::filename(filepath);
                    Helpers::enforceUniqueName(name, isNameInUse);
                    setName(name);
                },
                []() -> bool
                {
                    return FileDialog::instance().isDone();
                }
            );
        }
    }
    // If this cubemap was created from Texture2D faces, these are
    // pre-selected in the editor, otherwise new ones have to be selected from
    // scratch
    if (ImGui::Button("Reload from resources", ImVec2(-1, 0)))
    {
        ImGui::OpenPopup("##editCubemapPopup");
        editorGuiData_ = {};
        if (isCreatedFromFaces_)
        {
            for (int i=0; i<6; i++)
            {
                if (!sourceFaces_[i].valid())
                    continue;
                editorGuiData_.selectedTextureResources[i] = sourceFaces_[i];
                editorGuiData_.faceResolution =
                {
                    sourceFaces_[i]->width(),
                    sourceFaces_[i]->height()
                };
            }
        }
    }
    if (ImGui::BeginPopup("##editCubemapPopup"))
    {
        if
        (
            renderEditorButtonGui
            (
                editorGuiData_,
                resources,
                "Reload from resources"
            )
        )
        {
            dab.add
            (
                [this]()
                {
                    set(editorGuiData_.selectedTextureResources);
                }
            );
        }
        ImGui::EndPopup();
    }
}

//----------------------------------------------------------------------------//

void Texture3DResource::EditorGuiData::reset
(
    TextureNDResource<vir::TextureBuffer3D>& ref
)
{
    resolution = {ref.width(), ref.height(), ref.depth()};
    internalFormat = ref.internalFormat();
}

//----------------------------------------------------------------------------//

bool Texture3DResource::EditorGuiData::isUnedited
(
    TextureNDResource<vir::TextureBuffer3D>& ref
)
{
    return resolution == glm::ivec3{ref.width(), ref.height(), ref.depth()} && 
        internalFormat == ref.internalFormat();
}

//----------------------------------------------------------------------------//

bool Texture3DResource::EditorGuiData::renderResolutionEditorGui(int maxSize)
{
    if (ImGui::InputInt3("##t3drResolution", glm::value_ptr(resolution)))
    {
        resolution = glm::clamp(resolution, 1, maxSize);
        return true;
    }
    return false;
}

//----------------------------------------------------------------------------//

bool Texture3DResource::set
(
    TextureNDResource<vir::TextureBuffer3D>::EditorGuiData& edg
)
{
    auto cedg = (Texture3DResource::EditorGuiData*)&edg;
    return this->set
    (
        cedg->resolution.x, cedg->resolution.y, cedg->resolution.z, 
        edg.internalFormat
    );
}

//----------------------------------------------------------------------------//

bool Texture3DResource::renderEditorButtonGui
(
    EditorGuiData& egd, 
    const UPtrVector<Resource>& resources,
    const std::string& label
)
{
    bool result = false;
    ImGui::Text(
R"(Create a blank texture, useful for e.g., 
shader data storage via imageLoad and
imageStore operations. By default, data
written to these textures is not saved 
within the project (see the "Save 
contents" option in their settings))");
    ImGui::Separator();
    Texture3DResource::renderEditorGui(egd, 11);
    if (ImGui::Button(label.c_str(), ImVec2(-1, 0)))
    {
        result = true;
    }
    Helpers::renderTextureMemoryEstimateGui
    (
        egd.nPixels(),
        egd.internalFormat,
        false
    );
    return result;
}

}

template class ShaderThing::TextureNDResource<vir::TextureBuffer2D>;
template class ShaderThing::TextureNDResource<vir::TextureBuffer3D>;
template class ShaderThing::TextureNDResource<vir::CubeMapBuffer>;