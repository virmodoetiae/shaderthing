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

#include "vir/include/vir.h"

#include "shaderthing/include/app.h"
#include "shaderthing/include/bytedata.h"
#include "shaderthing/include/filedialog.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"

namespace ShaderThing
{

void App::renderExportMenuGui()
{
    auto& es = exportState;
    float fontSize(ImGui::GetFontSize());
    ImGui::Text("Export type                 ");
    ImGui::SameLine();

    static std::map<ExportType, const char*> exportTypeToName = {
        {ExportType::Image, "Image"},
        {ExportType::GIF, "GIF"},
        {ExportType::VideoFrames, "Video frames"}
    };

    ImGui::PushItemWidth(-1);
    if 
    (
        ImGui::BeginCombo
        (
            "##exportTypeSelector", 
            exportTypeToName[es.type]
        )
    )
    {
        for(auto e : exportTypeToName)
        {
            bool disabled
            (
                e.first == ExportType::GIF && 
                !es.gifEncoder->canRunOnDeviceInUse()
            );
            if (disabled)
                ImGui::BeginDisabled();
            if 
            (
                ImGui::Selectable
                (
                    disabled ? 
                    "GIF (requires OpenGL v4.3 or above)" :
                    e.second
                )
            )
            {
                es.type = e.first;
                // Ensure valid GIF fps (can only be such that the resulting
                // frame duration is an integer number of hundreds of a second)
                if (es.type == ExportType::GIF)
                    es.fps = 
                        100.f/int(100.f/std::min(es.fps,100.f)+.5f);
            }
            if (disabled)
                ImGui::EndDisabled();
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();

    if (es.type != ExportType::Image)
    {
        ImGui::Text("Start time                  ");
        ImGui::SameLine();
        ImGui::PushItemWidth(-1);
        ImGui::InputFloat("##exporterStartTime", &es.startTime);
        ImGui::PopItemWidth();
        ImGui::Text("End time                    ");
        ImGui::SameLine();
        ImGui::PushItemWidth(-1);
        ImGui::InputFloat("##exporterEndTime", &es.endTime);
        ImGui::PopItemWidth();
        ImGui::Text("Target FPS                  ");
        ImGui::SameLine();
        ImGui::PushItemWidth(-1);
        bool fpsChanged = ImGui::InputFloat
        (
            "##exporterFps", 
            &es.fps, 
            0.0f, 
            0.0f, 
            "%.2f"
        );
        ImGui::PopItemWidth();
        
        ImGui::PushItemWidth(-1);
        if (es.type == ExportType::GIF)
        {
            // Ensure valid GIF fps (can only be such that the resulting frame
            // duration is an integer number of hundreds of a second)
            if (fpsChanged)
                es.fps = 
                    100.f/int(100.f/std::min(es.fps,100.f)+.5f);
            
            ImGui::Text("Palette bit depth           ");
            if 
            (
                ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
                ImGui::BeginTooltip()
            )
            {
                ImGui::Text(
R"(Determines the GIF palette size. The number of colors in the palette is 
2^(palette bit depth))");
                ImGui::EndTooltip();
            }
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            ImGui::SliderInt
            (
                "##exporterGifPaletteBitDepth", 
                (int*)&es.gifPaletteBitDepth, 
                1, 
                8
            );
            ImGui::PopItemWidth();

            ImGui::Text("Palette mode                ");
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            if 
            (
                ImGui::BeginCombo
                (
                    "##paletteModeSelector", 
                    vir::GifEncoder::paletteModeToName[es.gifPaletteMode]
                )
            )
            {
                for(auto e : vir::GifEncoder::paletteModeToName)
                {
                    if (ImGui::Selectable(e.second))
                        es.gifPaletteMode = e.first;
                }
                ImGui::EndCombo();
            }
            ImGui::PopItemWidth();
            
            ImGui::Text("Transparency cutoff         ");
            if 
            (
                ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
                ImGui::BeginTooltip()
            )
            {
                ImGui::Text(
R"(Alpha channel threshold below which (threshold excluded) a pixel is considered
as fully transparent. If set to 0, the output GIF file is fully opaque with no
transparency)");
                ImGui::EndTooltip();
            }
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            ImGui::SliderInt
            (
                "##exportToolAlphaCutoff", 
                (int*)&es.gifAlphaCutoff, 
                0, 
                255
            );
            ImGui::PopItemWidth();
            ImGui::Text("Color dithering             ");
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            if 
            (
                ImGui::BeginCombo
                (
                    "##gifDitheringSelector", 
                    vir::Quantizer::Settings::ditherModeToName.at
                    (
                        es.gifDitherMode
                    ).c_str()
                )
            )
            {
                for(auto e : vir::Quantizer::Settings::ditherModeToName)
                {
                    if (ImGui::Selectable(e.second.c_str()))
                    {
                        es.gifDitherMode = e.first;
                        break;
                    }
                }
                ImGui::EndCombo();
            }
            ImGui::PopItemWidth();
        }
    }
    if (es.type != ExportType::Image)
        ImGui::Text("Render passes per frame     ");
    else
        ImGui::Text("Render passes               ");
    ImGui::SameLine();
    ImGui::PushItemWidth(-1);
    ImGui::InputInt("##nRenderPasses", (int*)&es.nRenderPasses);
    es.nRenderPasses = 
        std::min(std::max(1u, es.nRenderPasses), 32768u);
    ImGui::PopItemWidth();
    if (es.nRenderPasses > 1 && es.type != ExportType::Image)
    {
        ImGui::Text("Multi-pass first frame only ");
        ImGui::SameLine();
        ImGui::Checkbox
        (
            "##exportAreRenderPassesOnFirstFrameOnly", 
            &es.areRenderPassesOnFirstFrameOnly
        );
    }

    ImGui::Text("Reset iFrame after export   ");
    ImGui::SameLine();
    ImGui::Checkbox
    (
        "##resetFrameCounterAfterExport", 
        &es.resetFrameCounterAfterExport
    );

    //--------------------------------------------------------------------------

    auto window = vir::Window::instance();

    ImGui::Separator();
    ImGuiTableFlags flags = 
        ImGuiTableFlags_BordersV | 
        ImGuiTableFlags_BordersOuterH |
        ImGuiTableFlags_SizingFixedFit;
    if (ImGui::BeginTable("##exportResolutionTable", 3, flags))
    {
        // Declare columns
        static ImGuiTableColumnFlags flags = 0;
        ImGui::TableSetupColumn("Layer name", flags, 9.f*fontSize);
        ImGui::TableSetupColumn("Export resolution", flags, 9.25f*fontSize);
        ImGui::TableSetupColumn("Clear policy", flags, 9.5f*fontSize);
        ImGui::TableHeadersRow();

        glm::ivec2 outputResolution = es.outputResolution;
        float& outputScale = es.outputResolutionScale;
        bool& outputResolutionChanged = es.cache.outputResolutionChanged;
        
        // Actual table render -------------------------------------------------
        int nRows = (int)layers.size();
        for (int row = 0; row < nRows+1; row++)
        {
            int col = 0;
            
            ImGui::PushID(row);
            ImGui::TableNextRow(0, 1.6*fontSize);
            
            if (row == 0) //
            {
                ImGui::TableSetColumnIndex(col++);
                ImGui::Text("Output image");
                
                ImGui::TableSetColumnIndex(col++);
                ImGui::PushItemWidth(6.75*fontSize);
                glm::ivec2 outputResolution0 = outputResolution;
                ImGui::InputInt2
                (
                    "##exportResolution", 
                    glm::value_ptr(outputResolution)
                );  
                if (outputResolution0.x != outputResolution.x)
                {
                    outputResolution.y = 
                        std::max(outputResolution.x/window->aspectRatio(), 1.f);
                    outputResolutionChanged = true;
                }
                else if (outputResolution0.y != outputResolution.y)
                {
                    outputResolution.x = 
                        std::max(outputResolution.y*window->aspectRatio(), 1.f);
                    outputResolutionChanged = true;
                }
                outputResolution.x=std::max(outputResolution.x, 1);
                outputResolution.y=std::max(outputResolution.y, 1);
                if (outputResolutionChanged)
                {
                    outputScale = 
                        outputResolution.x > outputResolution.y ?
                        (float)outputResolution.x/window->width() :
                        (float)outputResolution.y/window->height();
                }
                es.outputResolution = outputResolution;
                ImGui::PopItemWidth();
                ImGui::TableSetColumnIndex(col++);
                ImGui::PopID();
                continue;
            }
            
            auto& layer = layers[row-1];
            bool layerRendersToWindow
            (
                layer->renderingTarget() == Layer::RenderState::Target::Window
            );
            auto& les = layer->exportSettings;
            auto& layerClearPolicy = les.clearPolicy;
            auto& layerWindowResolutionScale = les.windowResolutionScale;
            auto& layerExportResolution = les.resolution;
            auto& layerExportScale = les.resolutionScale;
            auto& layerRescale = les.rescaleWithOutput;

            // Column 0 --------------------------------------------------------
            ImGui::TableSetColumnIndex(col++);
            ImGui::PushItemWidth(-1);
            ImGui::Text(layer->name().c_str());
            ImGui::PopItemWidth();

            // Column 1 --------------------------------------------------------
            ImGui::TableSetColumnIndex(col++);
            ImGui::PushItemWidth(6.75*fontSize);
            if (outputResolutionChanged)
            {
                layerWindowResolutionScale = outputScale;
                if (layerRescale)
                    layerExportResolution = 
                        layer->resolution()*
                        layerExportScale*outputScale + .5f;
            }
            else if (!layerRendersToWindow)
            {
                glm::ivec2 layerExportResolution0 = layerExportResolution;
                bool layerExportResolutionChanged = 
                    ImGui::InputInt2
                    (
                        "##exporterLayerResolution", 
                        glm::value_ptr(layerExportResolution)
                    );
                if (layerExportResolution0.x != layerExportResolution.x)
                {
                    layerExportResolution.y = 
                        std::max
                        (
                            layerExportResolution.x/layer->aspectRatio(),
                            1.f
                        );
                }
                else if (layerExportResolution0.y != layerExportResolution.y)
                    layerExportResolution.x = 
                        std::max
                        (
                            layerExportResolution.y*layer->aspectRatio(),
                            1.f
                        );
                if (layerExportResolutionChanged)
                {
                    layerExportScale =
                        layerExportResolution.x > layerExportResolution.y ?
                        (float)layerExportResolution.x/outputScale/
                            layer->resolution().x :
                        (float)layerExportResolution.y/outputScale/
                            layer->resolution().y;
                }
            }
            else
            {
                layerExportResolution = outputResolution;
                ImGui::BeginDisabled();
                ImGui::InputInt2
                (
                    "##exporterResolution", 
                    glm::value_ptr(layerExportResolution)
                );
                ImGui::EndDisabled();
            }
            ImGui::PopItemWidth();
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            bool layerRescale0(layerRescale);
            if (layerRendersToWindow)
                ImGui::BeginDisabled();
            if 
            (
                ImGui::Button
                (
                    layerRescale ? 
                    ICON_FA_LOCK : 
                    ICON_FA_LOCK_OPEN, 
                    {-1,0}
                )
            )
                layerRescale = !layerRescale;
            if 
            (
                ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) &&
                ImGui::BeginTooltip()
            )
            {
                if (layerRescale)
                    ImGui::Text(
ICON_FA_LOCK " - The layer resolution will rescale\nwith the output resolution"
                    );
                else
                    ImGui::Text(
ICON_FA_LOCK_OPEN " - The layer resolution will not rescale\nwith the output "
"resolution"
                    );
                ImGui::EndTooltip();
            }
            if (layerRendersToWindow)
                ImGui::EndDisabled();
            if (layerRescale && !layerRescale0)
            {
                layerExportScale = 1;
                layerExportResolution = 
                    (glm::vec2)layer->resolution()*
                    layerExportScale*outputScale + .5f;
            }
            ImGui::PopItemWidth();

            // Column 2 --------------------------------------------------------
            ImGui::TableSetColumnIndex(col++);
            if (!layerRendersToWindow)
            {
                static std::map
                <
                    Layer::ExportSettings::FramebufferClearPolicy, 
                    std::string
                > frameBufferClearPolicyToName
                {
                    {
                        Layer::ExportSettings::FramebufferClearPolicy::
                        ClearOnEveryFrameExport, 
                        "On every frame"
                    },
                    {
                        Layer::ExportSettings::FramebufferClearPolicy::
                        ClearOnFirstFrameExport, 
                        "On first frame"
                    },
                    {Layer::ExportSettings::FramebufferClearPolicy::
                        None, 
                        "None"
                    }
                };
                auto selectedExportClearPolicy = 
                        frameBufferClearPolicyToName.at(layerClearPolicy);
                ImGui::PushItemWidth(-1);
                if 
                (
                    ImGui::BeginCombo
                    (
                        "##layerExportClearPolicy",
                        selectedExportClearPolicy.c_str()
                    )
                )
                {
                    for (auto entry : frameBufferClearPolicyToName)
                    {
                        if (ImGui::Selectable(entry.second.c_str()))
                            layerClearPolicy = entry.first;
                    }
                    ImGui::EndCombo();
                }
                ImGui::PopItemWidth();
            }
            
            ImGui::PopID();

            layerExportResolution.x=std::max(layerExportResolution.x, 1);
            layerExportResolution.y=std::max(layerExportResolution.y, 1);
        }
        outputResolutionChanged = false;
        ImGui::EndTable();
    }

    //--------------------------------------------------------------------------

    ImGui::Separator();

    bool disableExportButton = es.isActive || renderState.isPaused;
    if (disableExportButton)
        ImGui::BeginDisabled();
    if 
    (
        ImGui::Button
        (
            es.isActive ? 
            (
                es.gifPaletteMode == PaletteMode::StaticAveraged && 
                !es.isAveragedPaletteReady ?
                "Computing averaged palette..." :
                "Exporting..." 
            ) : 
            "Export", 
            {-1,0}
        ))
    {
        std::vector<std::string> filters;
        if (es.type == ExportType::GIF)
            filters = {"Image files (*.gif)", "*.gif"};
        else
            filters = {"Image files (*.png)", "*.png"};
        if
        (
            FileDialog::instance().runSaveFileDialog
            (
                "Export graphics to file",
                filters
            )
        )
        {
            // Will begin export once the output filepath for the export is
            // provided
            deferredActionBuffer.add
            (
                [this]()
                {
                    if (FileDialog::instance().hasSelection())
                        beginExport();
                },
                // Also between frames, so that the rendering tiles, if any,
                // are reset to one right away by beginExport
                [this]()
                {
                    return 
                        FileDialog::instance().isDone() &&
                        renderState.tileIndex == 0;
                }
            );
        }
    }
    if (disableExportButton)
        ImGui::EndDisabled();

    if (es.isActive)
    {   
        // In render passes, one of which is rendered per main loop iteration
        unsigned int nPassesDone = 
            es.frameIndex*es.nRenderPassesOfCurrentFrame() + 
            renderState.passIndex;
        if (es.areRenderPassesOnFirstFrameOnly && es.frameIndex > 0)
            nPassesDone += es.nRenderPasses - 1u;
        float progress = (float)nPassesDone/es.nRenderPassesTotal();
        float rate = 
            1./
            es.nRenderPassesTotal()/
            std::max
            (
                vir::Window::instance()->time()->smoothOuterTimestep(), 
                1e-4f
            );
        std::string text = 
            Helpers::format(100.f*progress, 1)+" % | "+
            Helpers::format((1.-progress)/rate, 1)+" s left";
        ImGui::ProgressBar
        (
            progress, 
            ImVec2(-1, 0.0f),
            text.c_str()
        );
    }
}

}
