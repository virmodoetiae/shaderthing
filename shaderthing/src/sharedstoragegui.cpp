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
#include "thirdparty/imgui/imgui_extensions.h"
#include "thirdparty/imgui/imgui_internal.h"
#include "thirdparty/imgui/misc/cpp/imgui_stdlib.h"

#include "vir/include/vir.h"

#include "shaderthing/include/bytedata.h"
#include "shaderthing/include/sharedstorage.h"

namespace ShaderThing
{

//----------------------------------------------------------------------------//

bool SharedStorage::renderGui()
{
    if (!gui_.isOpen)
        return false;
    if (!isSupported_)
    {
        ImGui::Text
        (
            "Not supported due to OpenGL version <= 4.2, requires >= 4.3"
        );
        return false;
    }
    bool shadersRequireRecompilation = false;
    const float fontSize = ImGui::GetFontSize();
    const float textWidth = 45.f*fontSize;
    if (gui_.isDetachedFromMenu)
    {
        ImGui::SetNextWindowSize(ImVec2(768, 512), ImGuiCond_FirstUseEver);
        static ImGuiWindowFlags windowFlags(ImGuiWindowFlags_NoCollapse);
        ImGui::Begin("Shared storage view", &gui_.isOpen, windowFlags);

        // Refresh icon if needed
        if (!gui_.isIconSet || gui_.isDocked != ImGui::IsWindowDocked())
        {
            gui_.isIconSet = vir::ImGuiRenderer::setWindowIcon
            (
                "Shared storage view", 
                ByteData::Icon::sTIconData, 
                ByteData::Icon::sTIconSize,
                false
            );
            gui_.isDocked = ImGui::IsWindowDocked();
        }
    }
    else
        ImGui::Dummy({textWidth, 0});

    static const std::unordered_map<Block::IntType, const char*> 
        intTypeToName =
        {
            {Block::IntType::UI64, "Uint 64-bit"},
            {Block::IntType::UI32, "Uint 32-bit"},
            {Block::IntType::I64, "Int 64-bit"},
            {Block::IntType::I32, "Int 32-bit"},
        };
    static auto intType = block_->intType();
    static auto floatType = block_->floatType();
    static auto nFloatComponents = block_->nFloatComponents();
    static auto intDataSize = block_->intDataSize();
    static auto floatDataSize = block_->floatDataSize();
    if (newInstance_)
    {
        intType = block_->intType();
        floatType = block_->floatType();
        nFloatComponents = block_->nFloatComponents();
        intDataSize = block_->intDataSize();
        floatDataSize = block_->floatDataSize();
        newInstance_ = false; // Stupid, ugly trick to avoid having these
                              // static values not resetting on project reset/
                              // reload
    }
    // Data settings -----------------------------------------------------------

    if
    (
        ImGui::CollapsingHeader
        (
            "Data settings",
            ImGuiTreeNodeFlags_DefaultOpen
        )
    )
    {
        static const std::unordered_map<Block::FloatType, const char*>
            floatTypeToName =
            {
                {Block::FloatType::F64, "Float 64-bit"},
                {Block::FloatType::F32, "Float 32-bit"}
            };
        if
        (
            ImGui::BeginTable
            (
                "##sharedStorageDataSettingsTable",
                4,
                ImGuiTableFlags_None
            )
        )
        {
            ImGui::TableSetupColumn
            (
                "##sharedStorageDataName",
                ImGuiTableColumnFlags_WidthFixed
            );
            ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn
            (
                "Components",
                ImGuiTableColumnFlags_WidthStretch
            );
            ImGui::TableHeadersRow();

            // ssiData row -----------------------------------------------------
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("ssiData ");
            ImGui::TableSetColumnIndex(1);
            ImGui::PushItemWidth(-FLT_MIN);
            if
            (
                ImGui::BeginCombo
                (
                    "##ssiDataTypeCombo",
                    intTypeToName.at(intType)
                )
            )
            {
                for (const auto& item : intTypeToName)
                {
                    if (ImGui::Selectable(item.second))
                        intType = item.first;
                }
                ImGui::EndCombo();
            }
            ImGui::PopItemWidth();
            ImGui::TableSetColumnIndex(2);
            ImGui::PushItemWidth(-FLT_MIN);
            if (ImGui::InputInt("##ssiDataSize", (int*)(&intDataSize)))
                intDataSize = std::min(std::max(intDataSize, 1u), 4096u);
            ImGui::PopItemWidth();
            // ssiData is scalar, so it has no components setting

            // ssfData row -----------------------------------------------------
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("ssfData ");
            ImGui::TableSetColumnIndex(1);
            ImGui::PushItemWidth(-FLT_MIN);
            if
            (
                ImGui::BeginCombo
                (
                    "##ssfDataTypeCombo",
                    floatTypeToName.at(floatType)
                )
            )
            {
                for (const auto& item : floatTypeToName)
                {
                    if (ImGui::Selectable(item.second))
                        floatType = item.first;
                }
                ImGui::EndCombo();
            }
            ImGui::PopItemWidth();
            ImGui::TableSetColumnIndex(2);
            ImGui::PushItemWidth(-FLT_MIN);
            if (ImGui::InputInt("##ssfDataSize", (int*)(&floatDataSize)))
                floatDataSize =
                    std::min(std::max(floatDataSize, 1u), 4194304u);
            ImGui::PopItemWidth();
            ImGui::TableSetColumnIndex(3);
            ImGui::PushItemWidth(-FLT_MIN);
            if
            (
                ImGui::BeginCombo
                (
                    "##ssfDataNComponentsCombo",
                    std::to_string(nFloatComponents).c_str()
                )
            )
            {
                for (unsigned int nCmpts = 1; nCmpts <= 4; nCmpts++)
                {
                    // Memory alignment issues when using a 3-component
                    // vector, it would required further dynamic typing
                    // shenanigans to address, and it would still occupy as
                    // much space in memory as a 4-component array so... just
                    // use that instead
                    if (nCmpts == 3)
                        continue;
                    if (ImGui::Selectable(std::to_string(nCmpts).c_str()))
                        nFloatComponents = nCmpts;
                }
                ImGui::EndCombo();
            }
            ImGui::PopItemWidth();
            ImGui::EndTable();
        }

        bool disabled = true;
        if 
        (
            intType != block_->intType() ||
            intDataSize != block_->intDataSize() ||
            floatType != block_->floatType() ||
            floatDataSize != block_->floatDataSize() ||
            nFloatComponents != block_->nFloatComponents()
        )
            disabled = false;
        if (disabled)
            ImGui::BeginDisabled();
        if (ImGui::Button("Update shared storage buffer", {-1, 0}))
        {
            shadersRequireRecompilation = true;
            resetBlockAndSSBO
            (
                intType,
                floatType,
                nFloatComponents,
                intDataSize,
                floatDataSize
            );
            intType = block_->intType();
            floatType = block_->floatType();
            nFloatComponents = block_->nFloatComponents();
            intDataSize = block_->intDataSize();
            floatDataSize = block_->floatDataSize();
        }
        if (disabled)
            ImGui::EndDisabled();
        if 
        (
            ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && 
            ImGui::BeginTooltip()
        )
        {
            float vSpace = ImGui::GetTextLineHeightWithSpacing();
            ImGui::Text("Important notes and tips:");
            ImGui::Dummy({-1, .25f*vSpace});
            ImGui::Bullet(); ImGui::Text(
"updating the storage buffer automatically recompiles all layers;");
            ImGui::Dummy({-1, .25f*vSpace});
            ImGui::Bullet(); ImGui::Text(
R"(using 64-bit types may require enabling additional OpenGL extensions from 
'Properties' -> 'OpenGL extensions'. The specific extension(s) to be enabled,
if any, will be dispalyed in the layer compilation error messages on storage
buffer update;)");
            ImGui::Dummy({-1, .25f*vSpace});
            ImGui::Bullet(); ImGui::Text(
R"(in GLSL, 64-bit floating point numbers should be declared with the 'lf' 
suffix (e.g., 'double x = 1.389lf;'), else they might be interpreted as 32-
bit floating point numbers. Similarly, 64-bit signed and unsigned integers
should be suffixed by 'l' and 'ul' respectively (e.g., 'uint64_t x = 1389l;',
'int64_t x = 1389ul;'))");
            ImGui::EndTooltip();
        }
    }

    // View settings -----------------------------------------------------------

    if 
    (
        ImGui::CollapsingHeader
        (
            "View settings", 
            ImGuiTreeNodeFlags_DefaultOpen
        )
    )
    {
        float controlsHeight = 8.*ImGui::GetTextLineHeightWithSpacing();
        if (block_->nFloatComponents() == 1)
            controlsHeight *= .8;
        {
            ImGui::BeginChild
            (
                "##sharedStorageIntControlsChild", 
                ImVec2(ImGui::GetContentRegionAvail().x * 0.30f, controlsHeight),
                false
            );
            ImGui::SeparatorText("ssiData");
        
            ImGui::Text("View start ");
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            if (ImGui::InputInt("##intStartIndex", (int*)(&gui_.intDataViewStartIndex)))
                gui_.intDataViewStartIndex = 
                    std::max
                    (
                        std::min
                        (
                            gui_.intDataViewStartIndex, 
                            gui_.intDataViewEndIndex
                        ),
                        0
                    );
            ImGui::PopItemWidth();
        
            ImGui::Text("View end   ");
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            ImGui::InputInt("##intEndIndex", (int*)(&gui_.intDataViewEndIndex));
                gui_.intDataViewEndIndex = 
                    std::max
                    (
                        std::min
                        (
                            gui_.intDataViewEndIndex, 
                            (int)block_->intDataSize()-1
                        ),
                        gui_.intDataViewStartIndex
                    );
            ImGui::PopItemWidth();
        
            ImGui::EndChild();
        }
        ImGui::SameLine();
        {
            ImGui::BeginChild
            (
                "##sharedStorageVecControlsChild", 
                ImVec2(0, controlsHeight),
                false
            );
            ImGui::SeparatorText("ssfData");

            ImGui::Text("View start        ");
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            if (ImGui::InputInt("##intStartIndex", (int*)(&gui_.floatDataViewStartIndex)))
                gui_.floatDataViewStartIndex = 
                    std::max
                    (
                        std::min
                        (
                            gui_.floatDataViewStartIndex, 
                            gui_.floatDataViewEndIndex
                        ),
                        0
                    );
            ImGui::PopItemWidth();
        
            ImGui::Text("View end          ");
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            ImGui::InputInt("##intEndIndex", (int*)(&gui_.floatDataViewEndIndex));
                gui_.floatDataViewEndIndex = 
                    std::max
                    (
                        std::min
                        (
                            gui_.floatDataViewEndIndex, 
                            (int)block_->floatDataSize()-1
                        ),
                        gui_.floatDataViewStartIndex
                    );
            ImGui::PopItemWidth();

            ImGui::Text("Show color        ");
            ImGui::SameLine();
            ImGui::Checkbox
            (
                "##floatDataShowColor", 
                &gui_.isFloatDataAlsoShownAsColor
            );

            ImGui::Text("Precision, format ");
            ImGui::SameLine();
            ImGui::PushItemWidth(10*fontSize);
            if 
            (
                ImGui::SliderInt
                (
                    "##floatDataPrecision", 
                    (int*)(&gui_.floatDataViewPrecision), 
                    0, 
                    15
                )
            )
            {
                gui_.floatDataViewFormat = 
                    "%."+
                    std::to_string(gui_.floatDataViewPrecision)+
                    (gui_.floatDataViewExponentialFormat ? "e" : "f");
            }
            ImGui::PopItemWidth();
            ImGui::SameLine();
            if 
            (
                ImGui::Button
                (
                    gui_.floatDataViewExponentialFormat ?
                    "Scientific" : "Decimal",
                    {-1, 0}
                )
            )
            {
                gui_.floatDataViewExponentialFormat = 
                    !gui_.floatDataViewExponentialFormat;
                gui_.floatDataViewFormat = 
                    "%."+
                    std::to_string(gui_.floatDataViewPrecision)+
                    (gui_.floatDataViewExponentialFormat ? "e" : "f");
            }
            if (block_->nFloatComponents() > 1)
            {
                ImGui::Text("Show components   ");
                static const char* labels[4] = {"x ", "y ", "z ", "w"};
                for (unsigned int i=0; i<block_->nFloatComponents(); i++)
                {
                    ImGui::SameLine();
                    std::string label = "##floatDataShowCmpt"+std::to_string(i);
                    ImGui::Checkbox(label.c_str(), &gui_.floatDataViewComponents[i]);
                    ImGui::SameLine();
                    ImGui::Text("%s", labels[i]);
                }
            }
            else
                gui_.floatDataViewComponents[0] = true;

            ImGui::EndChild();
        }
    }
    ImGui::Separator();

    buffer_->fenceSync(); // Ensure all shaders have finished writing data

    float rangeViewerHeight = 
        gui_.isDetachedFromMenu ? 
        ImGui::GetContentRegionAvail().y-
        1.25*ImGui::GetTextLineHeightWithSpacing() :
        9*ImGui::GetTextLineHeightWithSpacing();
    float indexColumnWidth = 0;

    {
        ImGui::BeginChild
        (
            "##sharedStorageIntRangeViewerChild", 
            ImVec2(ImGui::GetContentRegionAvail().x * 0.3f, rangeViewerHeight),
            false
        );
        if 
        (
            ImGui::BeginTable
            (
                "##sharedStorageIntDataTable", 
                2, 
                ImGuiTableFlags_BordersV | 
                ImGuiTableFlags_BordersH |
                ImGuiTableFlags_SizingFixedFit |
                ImGuiTableFlags_ScrollY,
                {0, 0}
            )
        )
        {
            indexColumnWidth = ImGui::GetContentRegionAvail().x/5;
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn
            (
                "Index", 
                0, 
                indexColumnWidth
            );
            ImGui::TableSetupColumn("Value", 0, -1);
            ImGui::TableHeadersRow();
            for 
            (
                int row = gui_.intDataViewStartIndex;
                row <= gui_.intDataViewEndIndex;
                row++
            )
            {
                ImGui::TableNextRow();
                ImGui::PushID(row);
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%d", row);
                ImGui::TableSetColumnIndex(1);
                block_->printInt(&ImGui::Text, row);
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
    }
    ImGui::SameLine();
    {
        ImGui::BeginChild
        (
            "##sharedStorageVecRangeViewerChild", 
            ImVec2(0, rangeViewerHeight),
            false
        );
        if 
        (
            ImGui::BeginTable
            (
                "##sharedStorageVecDataTable", 
                2, 
                ImGuiTableFlags_BordersV | 
                ImGuiTableFlags_BordersH |
                ImGuiTableFlags_SizingFixedFit |
                ImGuiTableFlags_ScrollY,
                {0, 0}
            )
        )
        {
            ImGui::TableSetupColumn
            (
                "Index", 
                0, 
                indexColumnWidth
            );
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Value", 0, -1);
            ImGui::TableHeadersRow();
            for 
            (
                int row = gui_.floatDataViewStartIndex;
                row <= gui_.floatDataViewEndIndex;
                row++
            )
            {
                ImGui::TableNextRow();
                ImGui::PushID(row);
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%d", row);
                ImGui::TableSetColumnIndex(1);
                
                if 
                (
                    gui_.isFloatDataAlsoShownAsColor &&
                    block_->nFloatComponents() == 4
                )
                {
                    block_->printFloatAsColor
                    (
                        &ImGui::ColorEdit4, 
                        row, 
                        ImGuiColorEditFlags_NoInputs
                    );
                    ImGui::SameLine();
                }
                for (unsigned int i=0; i<block_->nFloatComponents(); i++)
                {
                    if (!gui_.floatDataViewComponents[i])
                        continue;
                    block_->printFloat
                    (
                        &ImGui::Text, 
                        row, 
                        i, 
                        gui_.floatDataViewFormat.c_str()
                    );
                    if (i < block_->nFloatComponents()-1u)
                        ImGui::SameLine();
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
    }
    if (ImGui::Button("Clear storage buffer", {-1, 0}))
        clear();
    if (gui_.isDetachedFromMenu)
        ImGui::End();
    return shadersRequireRecompilation;
}

//----------------------------------------------------------------------------//

bool SharedStorage::renderMenuItemGui()
{
    bool shadersRequireRecompilation = false;
    ImGui::PushID(0);
    if 
    (
        ImGui::SmallButton
        (
            gui_.isDetachedFromMenu ? 
            ICON_FA_WINDOW_MAXIMIZE : 
            ICON_FA_ARROW_RIGHT
        )
    )
        gui_.isDetachedFromMenu = !gui_.isDetachedFromMenu;
    ImGui::PopID();
    ImGui::SameLine();
    if (!gui_.isDetachedFromMenu)
    {
        if (ImGui::BeginMenu("Shared storage viewer"))
        {
            gui_.isOpen = true;
            shadersRequireRecompilation = renderGui();
            ImGui::EndMenu();
        }
        else
            gui_.isOpen = false;
        return shadersRequireRecompilation;
    }
    ImGui::MenuItem("Shared storage viewer", NULL, &gui_.isOpen);
    return shadersRequireRecompilation;
}

}