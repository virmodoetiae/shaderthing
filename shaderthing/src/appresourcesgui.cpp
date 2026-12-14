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
#include "thirdparty/imgui/misc/cpp/imgui_stdlib.h"

#include "vir/include/vir.h"

#include "shaderthing/include/app.h"
#include "shaderthing/include/bytedata.h"
#include "shaderthing/include/filedialog.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/resource.h"
#include "shaderthing/include/statusbar.h"
#include "shaderthing/include/uniform.h"

namespace ShaderThing
{

typedef Uniform::Type Type;
typedef Uniform::ManagedType ManagedType;

#define START_ROW(row, column)                                          \
    ImGui::PushID(row);                                                 \
    ImGui::TableNextRow(0, 1.6*ImGui::GetFontSize());                   \
    column = 0;
#define END_ROW(row)                                                    \
    ImGui::PopID();                                                     \
    ++row;
#define START_COLUMN(column)                                            \
    ImGui::TableSetColumnIndex(column);                                 \
    ImGui::PushItemWidth(-1);
#define END_COLUMN(column)                                              \
    ++column;                                                           \
    ImGui::PopItemWidth();
#define NEXT_COLUMN(column)                                             \
    ImGui::TableSetColumnIndex(column++);

void App::renderResourcesMenuGui()
{
    if 
    (
        ImGui::SmallButton
        (
            Resource::gui.isDetachedFromControlPanel ? 
            ICON_FA_WINDOW_MAXIMIZE : 
            ICON_FA_ARROW_RIGHT
        )
    )
        Resource::gui.isDetachedFromControlPanel = 
            !Resource::gui.isDetachedFromControlPanel;
    ImGui::SameLine();
    if (!Resource::gui.isDetachedFromControlPanel)
    {
        if (ImGui::BeginMenu("Resource manager"))
        {
            Resource::gui.isOpen = true;
            renderResourcesTableGui();
            ImGui::EndMenu();
        }
        else
            Resource::gui.isOpen = false;
        return;
    }
    ImGui::MenuItem("Resource manager", NULL, &Resource::gui.isOpen);
}

//----------------------------------------------------------------------------//

void App::renderResourcesTableGui()
{
    if (!Resource::gui.isOpen)
        return;
    if (Resource::gui.isDetachedFromControlPanel)
    {
        ImGui::SetNextWindowSize(ImVec2(768, 384), ImGuiCond_FirstUseEver);
        static ImGuiWindowFlags windowFlags(ImGuiWindowFlags_NoCollapse);
        ImGui::Begin("Resource manager", &Resource::gui.isOpen, windowFlags);

        // Refresh icon if needed
        static bool isIconSet(false);
        static bool isWindowDocked(ImGui::IsWindowDocked());
        if (!isIconSet || isWindowDocked != ImGui::IsWindowDocked())
        {
            isIconSet = vir::ImGuiRenderer::setWindowIcon
            (
                "Resource manager", 
                ByteData::Icon::sTIconData, 
                ByteData::Icon::sTIconSize,
                false
            );
            isWindowDocked = ImGui::IsWindowDocked();
        }
    }

    float cursorPosY0 = ImGui::GetCursorPosY();
    float fontSize = ImGui::GetFontSize();
    static float tableHeight = 0;
    ImGuiTableFlags flags = 
        ImGuiTableFlags_BordersV | 
        ImGuiTableFlags_BordersOuterH |
        ImGuiTableFlags_SizingFixedFit;

    if (ImGui::BeginTable("##resourceTable", 6, flags, ImVec2(0., tableHeight)))
    {
        // Declare columns
        static ImGuiTableColumnFlags flags = 0;
        ImGui::TableSetupColumn("##resourceActions", flags, 4.0*fontSize);
        ImGui::TableSetupColumn("Name", flags, 10.0*fontSize);
        ImGui::TableSetupColumn("Type", flags, 7.0*fontSize);
        ImGui::TableSetupColumn("View", flags, 3.5*fontSize);
        ImGui::TableSetupColumn("Resolution", flags, 7.0*fontSize);
        ImGui::TableSetupColumn
        (
            "Format", 
            flags, 
            Resource::gui.isDetachedFromControlPanel ? 
            ImGui::GetContentRegionAvail().x : 7.0*fontSize
        );
        ImGui::TableHeadersRow();

        const int nRows = resources.size();
        for (int row=0; row<nRows; row++)
        {
            renderResourcesTableRowGui(row);
        }
        renderAddResourceButtonGui(nRows);
        tableHeight = (ImGui::GetCursorPosY()-cursorPosY0);
        ImGui::EndTable();
    }

    if (Resource::gui.isDetachedFromControlPanel)
        ImGui::End();
}

//----------------------------------------------------------------------------//

void App::renderResourcesTableRowGui(int row)
{
    UPtr<Resource>& resource = resources[row];
    float fontSize = ImGui::GetFontSize();
    int column = 0;
    START_ROW(row, column)
    START_COLUMN(column) // Actions column -------------------------------------
    bool disableDelete = resource->type() == Resource::Type::Texture2D && 
        ((Texture2DResource*)resource.get())->clientResources().size() > 0;
    if (disableDelete)
        ImGui::BeginDisabled();
    if (ImGui::Button(ICON_FA_TRASH, {1.7f*ImGui::GetFontSize(), 0}))
    {
        auto ptr = resource.get();
        deferredActionBuffer.add
        (
            [this, ptr]()
            {
                auto r = std::find(resources.begin(), resources.end(), ptr);
                if (r != resources.end())
                    resources.erase(r);
            }
        );
    }
    if (disableDelete)
    {
        ImGui::EndDisabled();
        ((Texture2DResource*)resource.get())->renderClientResourceLock();
    }
    else if 
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
        ImGui::BeginTooltip()
    )
    {
        ImGui::Text("Delete this resource");
        ImGui::EndTooltip();
    }
    ImGui::SameLine();
    // Names are unique across layers and resources, which is checked here
    // as resources do not know the layers
    auto isNameInUse = [this, skip = resource.get()](const std::string& name)
    {
        return isLayerOrResourceNameInUse(name, nullptr, skip);
    };
    // Any shader recompilation required by the changes made is requested by
    // the resource itself (see compileShadersIfRequestedByResources)
    resource->renderActionsButtonGui
    (
        resources,
        isNameInUse,
        deferredActionBuffer
    );
    if
    (
        resource->type() == Resource::Type::Texture2D &&
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) &&
        ((Texture2DResource*)resource.get())->clientResources().size() > 0
    )
    {
        ImGui::BeginTooltip();
        ImGui::Text(
R"(These settings only affect this texture and do not 
affect any cubemaps or animations using this texture)");
        ImGui::EndTooltip();
    }
    END_COLUMN(column)
    START_COLUMN(column) // Name column ----------------------------------------
    if (resource->type() != Resource::Type::Framebuffer)
    {
        if (ImGui::InputText("##resourceName", resource->namePtr()))
            Helpers::enforceUniqueName(*(resource->namePtr()), isNameInUse);
    }
    else
        ImGui::Text(resource->name().c_str());
    END_COLUMN(column)
    START_COLUMN(column) // Type column ----------------------------------------
    std::string typeName = Resource::typeToName.at(resource->type());
    ImGui::Text(typeName.c_str());
    END_COLUMN(column)
    START_COLUMN(column) // View column -------------------------------------
    float x = resource->width();
    float y = resource->height();
    float aspectRatio = x/y;
    auto previewTexture2D = 
    [&aspectRatio]
    (
        unsigned int nativeId, 
        float sideSize, 
        float offset
    )->void
    {
        ImVec2 previewSize;
        ImVec2 hoverSize{256,256};
        if (aspectRatio > 1.0)
        {
            previewSize = ImVec2(sideSize, sideSize/aspectRatio);
            hoverSize.y /= aspectRatio;
        }
        else
        { 
            previewSize = ImVec2(sideSize*aspectRatio, sideSize);
            hoverSize.x *= aspectRatio;
        }
        float startx = ImGui::GetCursorPosX();
        ImGui::SetCursorPosX(startx + offset);
        Helpers::imageWithOwnSampling
        (
            (ImTextureID)(nativeId),
            previewSize,
            {0,1},
            {1,0}
        );
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
        {
            Helpers::imageWithOwnSampling
            (
                (ImTextureID)(nativeId),
                hoverSize,
                {0,1},
                {1,0}
            );
            ImGui::EndTooltip();
        }
    };

    if 
    (
        resource->isInternalFormatUnsigned() || 
        resource->type() == Resource::Type::Texture3D
    )
        ImGui::Text("N/A");
    else if (resource->type() == Resource::Type::Cubemap)
    {
        auto cubemap = (CubemapResource*)resource.get();
        cubemap->renderPreview();
        aspectRatio = 4.f/3.f;
        previewTexture2D(cubemap->previewId(), 1.5*fontSize, 1.05*fontSize);
        aspectRatio = 1.0f;
    }
    else
    {
        unsigned int nativeId = 
            resource->type() == Resource::Type::AnimatedTexture2D ?
            ((const AnimatedTexture2DResource*)resource.get())->frameId():
            resource->id();
        previewTexture2D(nativeId, 1.5*fontSize, 1.05*fontSize);
    }
    END_COLUMN(column)
    START_COLUMN(column) // Resolution column ----------------------------------
    if (resource->type() == Resource::Type::Texture3D)
        ImGui::Text("%d x %d x %d", (int)x, (int)y, (int)resource->depth());
    else
    {
        ImGui::Text("%d x %d", (int)x, (int)y);
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
        {
            ImGui::Text("Aspect ratio: %.3f", aspectRatio);
            ImGui::EndTooltip();
        }
    }
    END_COLUMN(column)
    START_COLUMN(column) // Format column --------------------------------------
    ImGui::Text(resource->internalFormatName().c_str());
    END_COLUMN(column)
    END_ROW(row)
}

//----------------------------------------------------------------------------//

void App::renderAddResourceButtonGui(int row)
{
    static Texture2DResource::EditorGuiData edg2 = {};
    static Texture3DResource::EditorGuiData edg3 = {};
    static AnimatedTexture2DResource::EditorGuiData edga = {};
    static CubemapResource::EditorGuiData edgc = {};
    static CubemapResource::BlankEditorGuiData edgcb = {};

    int column = 0;
    START_ROW(row, column)
    NEXT_COLUMN(column)
    const char* createResourcePopupId = nullptr;
    if (ImGui::Button(ICON_FA_PLUS, ImVec2(-1,0)))
        ImGui::OpenPopup("##addResourcePopup");
    if (ImGui::BeginPopup("##addResourcePopup"))
    {
        if (ImGui::BeginMenu("Load from file"))
        {
            renderLoadResourceFromFileMenuItemGui<Texture2DResource>
            (
                "Texture-2D", 
                "Select an image",
                {
                    "Image files (.png,.jpg,.jpeg,.bmp,.tga,.hdr,.ktx2)", 
                    "*.png *.jpg *.jpeg *.bmp *.tga *.hdr *.ktx2"
                }
            );
            if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
            {
                ImGui::Text("Load any image file");
                ImGui::EndTooltip();
            }
            renderLoadResourceFromFileMenuItemGui<Texture3DResource>
            (
                "Texture-3D",
                "Select a KTX2 file",
                {
                    "KTX2 files (.ktx2)",
                    "*.ktx2"
                }
            );
            if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
            {
                ImGui::Text("Load a KTX2 file containing a 3D texture");
                ImGui::EndTooltip();
            }
            renderLoadResourceFromFileMenuItemGui<AnimatedTexture2DResource>
            (
                "Animated texture-2D", 
                "Select a GIF",
                {
                    "GIF files (.gif)", 
                    "*.gif"
                }
            );
            if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
            {
                ImGui::Text("Load a GIF file");
                ImGui::EndTooltip();
            }
            renderLoadResourceFromFileMenuItemGui<CubemapResource>
            (
                "Cubemap", 
                "Select an unfolded cube (4:3), panorama (2:1) or KTX2 image",
                {
                    "Image files (.png,.jpg,.jpeg,.bmp,.tga,.hdr,.ktx2)", 
                    "*.png *.jpg *.jpeg *.bmp *.tga *.hdr *.ktx2"
                }
            );
            if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
            {
                ImGui::Text(
R"(Load any image file containing unfolded cubemap
faces (4:3 aspect ratio, cross-ordered) or an 
equirectangular panorama (2:1 aspect ratio));
loading images of any other aspect ratio will
fail to generate a cubemap)"
);
                ImGui::EndTooltip();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Create blank"))
        {
            if (ImGui::MenuItem("Texture-2D"))
                createResourcePopupId = "##createTexture2DPopup";
            if (ImGui::MenuItem("Texture-3D"))
                createResourcePopupId = "##createTexture3DPopup";
            if (ImGui::MenuItem("Cubemap"))
                createResourcePopupId = "##createBlankCubemapPopup";
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Create from resources"))
        {
            if (ImGui::MenuItem("Animated texture-2D"))
                createResourcePopupId = "##createAnimatedTexture2DPopup";
            if (ImGui::MenuItem("Cubemap"))
                createResourcePopupId = "##createCubemapPopup";
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
    }

    if (createResourcePopupId)
        ImGui::OpenPopup(createResourcePopupId);
    renderCreateResourcePopup<Texture2DResource>
    (
        "Create texture-2D", 
        "##createTexture2DPopup", 
        edg2
    );
    renderCreateResourcePopup<Texture3DResource>
    (
        "Create texture-3D",
        "##createTexture3DPopup",
        edg3
    );
    renderCreateResourcePopup<CubemapResource>
    (
        "Create cubemap",
        "##createBlankCubemapPopup",
        edgcb
    );
    renderCreateResourcePopup<AnimatedTexture2DResource>
    (
        "Create animated texture-2D", 
        "##createAnimatedTexture2DPopup", 
        edga
    );
    renderCreateResourcePopup<CubemapResource>
    (
        "Create cubemap", 
        "##createCubemapPopup", 
        edgc
    );

    END_ROW(row)
}

//----------------------------------------------------------------------------//

template<typename ResourceType>
void App::renderLoadResourceFromFileMenuItemGui
(
    const std::string& text,
    const std::string& dialogTitle,
    const std::vector<std::string>& dialogFilters
)
{
    if (ImGui::MenuItem(text.c_str()))
    {
        if
        (
            FileDialog::instance().runOpenFileDialog
            (
                dialogTitle,
                dialogFilters,
                ".",
                true // Multiple selection
            )
        )
        {
            deferredActionBuffer.add
            (
                [this]()
                {
                    if (!FileDialog::instance().hasSelection()) // Cancelled
                        return;
                    const auto& filepaths = FileDialog::instance().selection();
                    std::string invalidFilenames;
                    int nInvalid = 0;
                    for (const auto& filepath : filepaths)
                    {
                        UPtr<Resource> resource =
                            ResourceType::create(filepath);
                        std::string name = Helpers::filename(filepath);
                        if (!resource.valid())
                        {
                            invalidFilenames +=
                                (nInvalid++ > 0 ? ", " : "") + name;
                            continue;
                        }
                        Helpers::enforceUniqueName
                        (
                            name,
                            [this](const std::string& candidate)
                            {
                                return isLayerOrResourceNameInUse
                                (
                                    candidate,
                                    nullptr
                                );
                            }
                        );
                        resource->setName(name);
                        resources.push_back(std::move(resource));
                    }
                    if (nInvalid == 0)
                        return;
                    // TODO actual popup modal mechanism would be better
                    if (filepaths.size() == 1)
                        StatusBar::queueTemporaryMessage
                        (
                            "Selected file is invalid or corrupted"
                        );
                    else
                        StatusBar::queueTemporaryMessage
                        (
                            "Invalid or corrupted files not loaded: "+
                            invalidFilenames
                        );
                },
                []() -> bool
                {
                    return FileDialog::instance().isDone();
                }
            );
        }
    }
}

//----------------------------------------------------------------------------//

template<typename ResourceType, typename EditorGuiDataType>
void App::renderCreateResourcePopup
(
    const std::string& label,
    const std::string& popupId,
    EditorGuiDataType& egd
)
{
    if (ImGui::BeginPopup(popupId.c_str()))
    {
        if 
        (
            ResourceType::renderEditorButtonGui
            (
                egd, 
                resources, 
                label.c_str()
            )
        )
        {
            deferredActionBuffer.add
            (
                [this, &egd]()
                {
                    auto resource = ResourceType::create(egd);
                    if (!resource.valid())
                    {
                        StatusBar::queueTemporaryMessage
                        (
                            "Could not create the requested resource"
                        );
                        return;
                    }
                    resources.emplace_back(std::move(resource));
                    egd = {};
                }
            );
        }
        ImGui::EndPopup();
    }
}

}
