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
#include "thirdparty/imgui/misc/cpp/imgui_stdlib.h"

#include "vir/include/vir.h"

#include "shaderthing/include/app.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/resource.h"
#include "shaderthing/include/shareduniforms.h"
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

void App::renderUniformsTabGui(Layer* layer)
{
    //--------------------------------------------------------------------------
    auto& su = *(sharedUniforms);

    std::string uniformFrameName = "##uniformsFrame"+std::to_string(layer->id);
    // Leaves room for the status bar below
    ImGui::BeginChild
    (
        uniformFrameName.c_str(),
        ImVec2(-1, -StatusBar::height()),
        false
    );

    int nColumns = 5;
    static auto tableColumnSetup = []()
    {
        float fontSize = ImGui::GetFontSize();
        ImGui::TableSetupColumn("##actions", 0, 4*fontSize);
        ImGui::TableSetupColumn("Name", 0, 10*fontSize);
        ImGui::TableSetupColumn("Type", 0, 7*fontSize);
        ImGui::TableSetupColumn("Bounds", 0, 3.5*fontSize);
        ImGui::TableSetupColumn
        (
            "Value", 
            0, 
            ImGui::GetContentRegionAvail().x
        );
    };

    auto flags = 
        ImGuiTableFlags_BordersV | 
        ImGuiTableFlags_BordersOuterH |
        ImGuiTableFlags_SizingFixedFit;

    if (ImGui::BeginTable("##layerUniformTable", nColumns, flags))
    {
        tableColumnSetup();
        ImGui::TableHeadersRow();
        int row = 0;
        int column = 0;
        for(auto& uniform : layer->fragment.uniforms)
        {
            renderUniformsTableRowGui(row++, uniform, layer);
        }
        // Render the "Create new uniform" button
        START_ROW(row, column)
        START_COLUMN(column)
        if (ImGui::Button(ICON_FA_PLUS, ImVec2(-1, 0)))
        {
            auto& u = Uniform::create(&layer->fragment);
            layer->cache.uncompiledUniforms.emplace_back(u.getWeak());
        }
        if 
        (
            ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
            ImGui::BeginTooltip()
        )
        {
            ImGui::Text("Add new uniform");
            ImGui::EndTooltip();
        }
        END_COLUMN(column)
        END_ROW(row)
        ImGui::EndTable();
    }

    auto nSharedUniforms = [&su]()
    {
        return (unsigned int)(su.fragment.uniforms.size()) - 
            su.userUniformsStartIndex;
    };
    if 
    (
        nSharedUniforms() > 0 && 
        ImGui::CollapsingHeader
        (
            "Shared uniforms", 
            ImGuiTreeNodeFlags_DefaultOpen
        )
    )
    {
        if (ImGui::BeginTable("##sharedUniformTable", nColumns, flags))
        {
            tableColumnSetup();
            for (unsigned int row=0; row < nSharedUniforms(); row++)
            {
                auto& uniform = su.fragment.uniforms[
                    row + su.userUniformsStartIndex];
                renderUniformsTableRowGui(row, uniform, layer);
            }
            ImGui::EndTable();
        }
    }

    if 
    (
        ImGui::CollapsingHeader
        (
            "Built-in uniforms", 
            ImGuiTreeNodeFlags_DefaultOpen
        )
    )
    {
        if (ImGui::BeginTable("##sharedUniformTable", nColumns, flags))
        {
            tableColumnSetup();
            renderBuiltInUniformsGui();
            ImGui::EndTable();
        }
    }
    
    ImGui::EndChild();

    StatusBar::renderGui();
}

//----------------------------------------------------------------------------//

// Render the default/built-in uniforms as a table and return the row count
int App::renderBuiltInUniformsGui()
{
    auto& su = *(sharedUniforms);
    int row = 0;
    int column;
    float fontSize = ImGui::GetFontSize();
    float halfButtonSize(1.7*fontSize);

    // iFrame --------------------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    if (ImGui::Button(ICON_FA_UNDO, ImVec2(halfButtonSize, 0)))
    {
        // Restart rendering
        deferredActionBuffer.add([this](){restartRendering();});
    }
    if 
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) &&
        ImGui::BeginTooltip()
    )
    {
        static ImVec4 ctrlRColor = 
            ImGui::GetStyle().Colors[ImGuiCol_TextDisabled];
        ImGui::Text("Restart rendering");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ctrlRColor);
        ImGui::Text("Ctrl+R");
        ImGui::PopStyleColor();
        ImGui::EndTooltip();
    }
    ImGui::SameLine();
    // Pause/resume rendering, which also affects iTime (but the
    // opposite is not true)
    if 
    (
        ImGui::Button
        (
            renderState.isPaused ? 
            ICON_FA_PLAY : 
            ICON_FA_PAUSE, 
            ImVec2(-1, 0)
        )
    )
    {
        toggleRenderingPaused(false);
        // When stopping rendering while tiled rendering is enabled,
        // make sure to render all the tiles to reach the end of the
        // shader frame
        if
        (
            renderState.isPaused && 
            renderState.isTiledRenderingEnabled
        )
            renderState.toggles.stepToNextFrame = true;
    }
    if (renderState.isPaused)
    {
        if (ImGui::Button(ICON_FA_STEP_FORWARD, {-1,0}))
            renderState.toggles.stepToNextFrame = true;
        else
        {
            // If tiled rendering is enabled, stepping by one shader frame
            // means stepping by nTiles app frames (since each app frame 
            // only renders a single shader tile), so the frame step is over
            // only once all tiles have been rendered (i.e., when tileIndex
            // is reset to 0)
            if (renderState.isTiledRenderingEnabled)
            {
                if (renderState.tileIndex == 0)
                    renderState.toggles.stepToNextFrame = false;
            }
            else
                renderState.toggles.stepToNextFrame = false;
        }
    }
    if 
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
        ImGui::BeginTooltip()
    )
    {
        ImGui::Text("Render next frame and increment\niTime by iTimeDelta");
        ImGui::EndTooltip();
    }
    NEXT_COLUMN(column)
    ImGui::Text("iFrame");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::UInt].c_str());
    NEXT_COLUMN(column)
    // No bounds
    NEXT_COLUMN(column)
    ImGui::Text("%d", renderState.frameIndex);
    END_ROW(row)

    // iTime --------------------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    if 
    (
        ImGui::Button
        (
            su.isTimeLooped ?
            ICON_FA_INFINITY : 
            ICON_FA_CIRCLE_NOTCH,
            ImVec2(halfButtonSize, 0)
        )
    )
        su.isTimeLooped = 
            !su.isTimeLooped;
    if 
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
        ImGui::BeginTooltip()
    )
    {
        ImGui::Text
        (
            su.isTimeLooped ? 
            "Disable loop" : 
            "Enable loop"
        );
        ImGui::EndTooltip();
    }
    ImGui::SameLine();
    if 
    (
        ImGui::Button
        (
            su.isTimePaused ? 
            ICON_FA_PLAY : 
            ICON_FA_PAUSE, 
            ImVec2(-1, 0)
        ) && !renderState.isPaused
    )
        su.isTimePaused = 
            !su.isTimePaused;
    if (su.isTimePaused)
    {
        if (ImGui::Button(ICON_FA_STEP_FORWARD, {-1,0}))
            su.toggles.stepToNextTimeStep = true;
        else 
            su.toggles.stepToNextTimeStep = false;
    }
    if 
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
        ImGui::BeginTooltip()
    )
    {
        ImGui::Text("Increment iTime by iTimeDelta");
        ImGui::EndTooltip();
    }
    NEXT_COLUMN(column)
    ImGui::Text("iTime");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::Float].c_str());
    NEXT_COLUMN(column)
    glm::vec2* bounds = &su.iTimeUniform->gui.bounds;
    bool boundsChanged = su.iTimeUniform->renderEditBoundsButtonGui();
    NEXT_COLUMN(column)
    auto iTimePtr = &su.iTime;
    if (!boundsChanged)
    {
        bounds->x = std::min(*iTimePtr, bounds->x);
        bounds->y = std::max(*iTimePtr, bounds->y);
    }
    ImGui::PushItemWidth(-1);
    if 
    (
        ImGui::SliderFloat
        (
            "##iTimeSlider", 
            iTimePtr, 
            bounds->x,
            bounds->y,
            "%.3f"
        ) || boundsChanged
    )
    {
        if (boundsChanged)
        {
            *iTimePtr = std::max(*iTimePtr, bounds->x);
            *iTimePtr = std::min(*iTimePtr, bounds->y);
        }
        su.iUserAction = true;
        su.toggles.updateDataRangeII = true;
    }
    ImGui::PopItemWidth();
    END_ROW(row)

    START_ROW(row, column)
    NEXT_COLUMN(column)
    if 
    (
        ImGui::Button
        (
            su.isTimeResetOnFrameCounterReset ? 
            ICON_FA_BAN " " ICON_FA_UNDO: 
            ICON_FA_CHECK " " ICON_FA_UNDO, 
            ImVec2(-1, 0)
        )
    )
        su.isTimeResetOnFrameCounterReset =
            !su.isTimeResetOnFrameCounterReset;
    if 
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
        ImGui::BeginTooltip()
    )
    {
        if (su.isTimeResetOnFrameCounterReset)
            ImGui::Text("Disable time reset on rendering restart");
        else
            ImGui::Text("Enable time reset on rendering restart");
        ImGui::EndTooltip();
    }
    END_ROW(row)

    // iTimeDelta --------------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    if 
    (
        ImGui::Button
        (
            su.isTimeDeltaSmooth ?
            ICON_FA_WAVE_SQUARE : 
            ICON_FA_SIGNATURE, 
            ImVec2(-1, 0)
        )
    )
        su.isTimeDeltaSmooth =
            !su.isTimeDeltaSmooth;
    if 
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
        ImGui::BeginTooltip()
    )
    {
        if (su.isTimeDeltaSmooth)
            ImGui::Text("Disable time step smoothing");
        else
            ImGui::Text("Enable time step smoothing");
        ImGui::EndTooltip();
    }
    // No actions
    NEXT_COLUMN(column)
    ImGui::Text("iTimeDelta");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::Float].c_str());
    NEXT_COLUMN(column)
    // No bounds
    NEXT_COLUMN(column)
    if 
    (
        renderState.isPaused || 
        su.isTimePaused
    )
    {
        ImGui::InputFloat
        (
            "##iTimeDeltaSliderFloat", 
            &su.iTimeDelta,
            0,
            0,
            "%.6f"
        );
        su.iTimeDelta = 
            std::max(su.iTimeDelta, 0.f);
        ImGui::SameLine();
        ImGui::Text("s");
    }
    else
        ImGui::Text("%.6f s", su.iTimeDelta);
    END_ROW(row)
    ImGui::Dummy({0, 0.1f*fontSize});

    // iRandom -------------------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    if 
    (
        ImGui::Button
        (
            su.isRandomNumberGeneratorPaused ? 
            ICON_FA_PLAY : 
            ICON_FA_PAUSE, 
            ImVec2(-1, 0)
        )
    )
        su.isRandomNumberGeneratorPaused = 
            !su.isRandomNumberGeneratorPaused;
    NEXT_COLUMN(column)
    ImGui::Text("iRandom");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::Float].c_str());
    NEXT_COLUMN(column)
    // No bounds
    NEXT_COLUMN(column)
    ImGui::Text("%.6f", su.iRandom);
    END_ROW(row)

    // iWindowAspectRatio --------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    // No actions
    NEXT_COLUMN(column)
    ImGui::Text("iWindowAspectRatio");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::Float].c_str());
    NEXT_COLUMN(column)
    // No bounds
    NEXT_COLUMN(column)
    ImGui::Text
    (
        "%.3f", su.iAspectRatio
    );
    END_ROW(row)
    ImGui::Dummy({0, 0.1f*fontSize});

    // iWindowResolution ---------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    // No actions
    NEXT_COLUMN(column)
    ImGui::Text("iWindowResolution");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::Int2].c_str());
    NEXT_COLUMN(column)
    // No bounds
    NEXT_COLUMN(column)
    ImGui::Text
    (
        "%d x %d", 
        (int)su.iResolution.x, 
        (int)su.iResolution.y
    );
    END_ROW(row)
    
    // iKeyboard -----------------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    if 
    (
        ImGui::Button
        (
            su.isKeyboardInputEnabled ? 
            ICON_FA_PAUSE : 
            ICON_FA_PLAY, 
            ImVec2(-1, 0)
        )
    )
        toggleKeyboardInputs();
    NEXT_COLUMN(column)
    ImGui::Text("iKeyboard");
    NEXT_COLUMN(column)
    ImGui::Text("vec3[]");
    NEXT_COLUMN(column)
    // No bounds
    NEXT_COLUMN(column)
    std::string pressed = "Pressed:";
    std::string held    = "Held:   ";
    std::string toggled = "Toggled:";
    for (int key=0; key<255; key++)
    {
        auto& keyData(su.iKeyboard[key]);
        if (keyData.x > 0)
            pressed += " "+vir::keyCodeToName[key];
        else if (keyData.y > 0)
            held += " "+vir::keyCodeToName[key];
        if (keyData.z > 0)
            toggled += " "+vir::keyCodeToName[key];
    }
    ImGui::Text(pressed.c_str());
    ImGui::Dummy({0, 0.1f*fontSize});
    ImGui::Text(held.c_str());
    ImGui::Dummy({0, 0.1f*fontSize});
    ImGui::Text(toggled.c_str());
    ImGui::Dummy({0, 0.1f*fontSize});
    END_ROW(row)
    
    // iMouse --------------------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    if 
    (
        ImGui::Button
        (
            su.isMouseInputEnabled ? 
            ICON_FA_PAUSE : 
            ICON_FA_PLAY, 
            ImVec2(-1, 0)
        )
    )
        toggleMouseInputs();
    if (ImGui::Button(ICON_FA_EDIT, ImVec2(-1, 0)))
        ImGui::OpenPopup("##iMouseSettings");
    if (ImGui::BeginPopup("##iMouseSettings"))
    {
        bool enabled = su.isMouseInputEnabled;
        std::string text = enabled ? "Disable inputs" : "Enable inputs";
        if (ImGui::Button(text.c_str(), ImVec2(20*fontSize, 0)))
            toggleMouseInputs();
        ImGui::Text("Clamp value to window resolution ");
        ImGui::SameLine();
        bool status = su.isMouseInputClampedToWindow;
        ImGui::Checkbox("##iMouseSettings_ClampValue", &status);
        if (status != su.isMouseInputClampedToWindow)
            setMouseInputsClamped(status);
        ImGui::Text("Input requires holding LMB       ");
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
        {
            ImGui::Text(
R"(If true, the iMouse uniform value will change on mouse 
motion only if the left mouse button (LMB) is held)");
            ImGui::EndTooltip();
        }
        ImGui::SameLine();
        ImGui::Checkbox
        (
            "##iMouseSettings_LMBHold", 
            &(su.mouseInputRequiresLMBHold)
        );
        ImGui::EndPopup();
    }
    NEXT_COLUMN(column)
    ImGui::Text("iMouse");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::Float4].c_str());
    NEXT_COLUMN(column)
    // No bounds
    NEXT_COLUMN(column)
    ImGui::Text
    (
        "%d, %d, %d, %d", 
        (int)su.iMouse.x, 
        (int)su.iMouse.y, 
        (int)su.iMouse.z, 
        (int)su.iMouse.w
    );
    if 
    (
        ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
        ImGui::BeginTooltip()
    )
    {
        ImGui::Text(
R"(The first two components (x, y) are the current x, y coordinates (with respect
to the lower-left corner of the ShaderThing window) of the mouse cursor if the
left mouse button is currently being held down. The last two components (z, w)
represent the x, y coordinates of the last left mouse button click, with their 
sign reversed. If the sign of the z component is positive, then the left mouse
is currently being held down)");
        ImGui::EndTooltip();
    }
    END_ROW(row)

    // iLook ---------------------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    if (ImGui::Button(ICON_FA_EDIT, ImVec2(-1, 0)))
        ImGui::OpenPopup("##iLookSettings");
    if (ImGui::BeginPopup("##iLookSettings"))
    {
        bool enabled = su.isCameraMouseInputEnabled;
        std::string text = enabled ? "Disable inputs" : "Enable inputs";
        if (ImGui::Button(text.c_str(), ImVec2(20*fontSize, 0)))
            toggleCameraMouseInputs();
        ImGui::Text("Input requires holding LMB       ");
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
        {
            ImGui::Text(
R"(If true, the iLook uniform value will change on mouse 
motion only if the left mouse button (LMB) is held)");
            ImGui::EndTooltip();
        }
        ImGui::SameLine();
        ImGui::Checkbox
        (
            "##iLookSettings_LMBHold", 
            &(su.cameraMouseInputRequiresLMBHold)
        );
        ImGui::Text("Mouse sensitivity ");
        ImGui::SameLine();
        ImGui::PushItemWidth(-1);
        ImGui::SliderFloat
        (
            "##iLookSensitivity", 
            &su.shaderCamera->mouseSensitivityRef(),
            1e-3,
            1
        );
        ImGui::PopItemWidth();
        ImGui::EndPopup();
    }
    NEXT_COLUMN(column)
    ImGui::Text("iLook");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::Float3].c_str());
    NEXT_COLUMN(column)
    // All cmpts always bounds in [-1, 1]
    NEXT_COLUMN(column)
    {
        glm::vec3 value = su.iLook;
        std::string format = Helpers::getFormat(value);
        ImGui::PushItemWidth(-1);
        if 
        (
            ImGui::SliderFloat3
            (
                "##iLookSlider", 
                glm::value_ptr(value), 
                -1,
                1,
                format.c_str()
            )
        )
        {
            value = glm::normalize(value);
            su.iLook = value;
            su.shaderCamera->setDirection(value);
            su.iUserAction = true;
            su.toggles.updateDataRangeII = true;
        }
        ImGui::PopItemWidth();
    }
    END_ROW(row)

    // iWASD ---------------------------------------------------------------
    START_ROW(row, column)
    NEXT_COLUMN(column)
    if (ImGui::Button(ICON_FA_EDIT, ImVec2(-1, 0)))
        ImGui::OpenPopup("##iWASDSettings");
    if (ImGui::BeginPopup("##iWASDSettings"))
    {
        bool enabled = su.isCameraKeyboardInputEnabled;
        std::string text = enabled ? "Disable inputs" : "Enable inputs";
        if (ImGui::Button(text.c_str(), ImVec2(20*fontSize, 0)))
            toggleCameraKeyboardInputs();
        ImGui::Text("Keyboard sensitivity ");
        ImGui::SameLine();
        ImGui::PushItemWidth(-1);
        ImGui::SliderFloat
        (
            "##iWASDSensitivity", 
            &su.shaderCamera->keySensitivityRef(),
            1e-1,
            50
        );
        ImGui::PopItemWidth();
        ImGui::EndPopup();
    }
    NEXT_COLUMN(column)
    ImGui::Text("iWASD");
    NEXT_COLUMN(column)
    ImGui::Text(vir::Shader::uniformTypeToName[Type::Float3].c_str());
    NEXT_COLUMN(column)
    bounds = &su.iWASDUniform->gui.bounds;
    boundsChanged = su.iWASDUniform->renderEditBoundsButtonGui();
    NEXT_COLUMN(column)
    {
        glm::vec3 value = su.iWASD;
        std::string format = Helpers::getFormat(value);
        if (!boundsChanged)
        {
            bounds->x = std::min(value.x, bounds->x);
            bounds->x = std::min(value.y, bounds->x);
            bounds->x = std::min(value.z, bounds->x);
            bounds->y = std::max(value.x, bounds->y);
            bounds->y = std::max(value.y, bounds->y);
            bounds->y = std::max(value.z, bounds->y);
        }
        ImGui::PushItemWidth(-1);
        if 
        (
            ImGui::SliderFloat3
            (
                "##iWASDSlider", 
                glm::value_ptr(value), 
                bounds->x,
                bounds->y,
                format.c_str()
            ) || boundsChanged
        )
        {
            if (boundsChanged)
            {
                value.x = std::max(value.x, bounds->x);
                value.x = std::min(value.x, bounds->y);
                value.y = std::max(value.y, bounds->x);
                value.y = std::min(value.y, bounds->y);
                value.z = std::max(value.z, bounds->x);
                value.z = std::min(value.z, bounds->y);
            }
            su.iWASD = value;
            su.shaderCamera->setPosition(value);
            su.iUserAction = true;
            su.toggles.updateDataRangeII = true;
        }
        ImGui::PopItemWidth();
    }
    END_ROW(row)
    return row;
}

//----------------------------------------------------------------------------//

bool App::renderUniformsTableRowGui
(
    int row,
    UPtr<Uniform>& uniform,
    Layer* layer
)
{
    float fontSize = ImGui::GetFontSize();
    int column;
    bool managed(uniform->managedType != ManagedType::None);
    if (managed) // Do not show managed (e.g., resourceResolution) uniforms
        return false;
    bool typeChanged = false;
    auto& su = *(sharedUniforms);
    
    START_ROW(row, column)

    START_COLUMN(column) // Action column --------------------------------------
    if (!managed)
    {
        float halfButtonSize(1.7*fontSize);
        if (ImGui::Button(ICON_FA_TRASH, ImVec2(halfButtonSize, 0)))
        {
            updateLayersDueToUniformDeletion(uniform);
        }
        if 
        (
            ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
            ImGui::BeginTooltip()
        )
        {
            ImGui::Text("Delete this uniform");
            ImGui::EndTooltip();
        }
        ImGui::SameLine();
        if 
        (
            ImGui::Button
            (
                uniform->isSharedByUser ?
                ICON_FA_ARROW_UP :
                ICON_FA_ARROW_DOWN,
                {-1, 0}
            )
        )
        {
            deferredActionBuffer.add
            (
                [&uniform, layer, this]()
                {
                    // Once shared, a uniform is declared in all layers
                    if
                    (
                        !uniform->isSharedByUser &&
                        isUniformNameInUse(uniform->name(), uniform.get(), true)
                    )
                    {
                        StatusBar::queueTemporaryMessage
                        (
                            "Uniform '"+uniform->name()+"' not shared, as "
                            "another layer has a uniform with the same name"
                        );
                        return;
                    }
                    uniform->isSharedByUser = !uniform->isSharedByUser;
                    if (uniform->isSharedByUser) // Status changed to shared
                        uniform->setOwner(&sharedUniforms->fragment);
                    else // Status changed to not shared any longer
                        uniform->setOwner(&layer->fragment);
                    for (auto& l : layers)
                        l->compileShader();
                }
            );
        }
        if 
        (
            ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && 
            ImGui::BeginTooltip()
        )
        {
            if (!uniform->isSharedByUser)
                ImGui::Text("Share this uniform across all layers");
            else
                ImGui::Text(
"Remove this uniform from shared\nuniforms across all layers"\
                );
            ImGui::EndTooltip();
        }
    }
    END_COLUMN(column)
    
    START_COLUMN(column) // Name column ----------------------------------------
    if (managed)
        ImGui::Text(uniform->name().c_str());
    else
    {
        // Uniforms that do not fit in their uniform block are not declared
        // (see vir::DynamicUniformBuffer::fits)
        const auto& buffer = uniform->owner()->uniformBuffer;
        bool fits = buffer->fits(uniform.get());
        if (!fits)
            ImGui::PushStyleColor(ImGuiCol_Text, {1,0,0,1}); // Red
        bool renamed = ImGui::InputText("##uniformName", &uniform->name());
        if (!fits)
        {
            ImGui::PopStyleColor();
            if
            (
                ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) &&
                ImGui::BeginTooltip()
            )
            {
                ImGui::Text
                (
                    "Not declared: %s exceed the %d bytes available",
                    uniform->isSharedByUser ?
                    "the shared uniforms" :
                    "the uniforms of this layer",
                    (int)buffer->maxSize()
                );
                ImGui::EndTooltip();
            }
        }
        if (renamed)
        {
            uniform->markForSubmissionToAllClientBuffers();
            // Unique among all uniforms declared in the same shaders
            Helpers::enforceUniqueName
            (
                uniform->name(),
                [this, &uniform](const std::string& name)
                {
                    return isUniformNameInUse
                    (
                        name,
                        uniform.get(),
                        uniform->isSharedByUser
                    );
                },
                true
            );
            uniform->updateResourceResolutionUniformName();
            updateLayersDueToUniformTypeOrNameChanged
            (
                uniform, 
                false // Do NOT recompile shaders automatically on rename
            );
        }
    }
    bool named(uniform->name().size() > 0);
    END_COLUMN(column)

    START_COLUMN(column) // Type column ----------------------------------------
    if (managed)
        ImGui::Text(vir::Shader::uniformTypeToName[uniform->type()].c_str());
    else if 
    (
        ImGui::BeginCombo
        (
            "##uniformTypeSelector", 
            vir::Shader::uniformTypeToName[uniform->type()].c_str()
        )
    )
    {
        static const bool areImagesSupported =
            vir::Window::instance()->context()->capabilities().images;
        for(auto uniformTypeName : Uniform::supportedTypeNames)
        {
            auto selectedType =
                vir::Shader::uniformNameToType[uniformTypeName];
            if
            (
                !areImagesSupported &&
                vir::ShaderBindingTable::isImage(selectedType)
            )
                continue;
            if (!ImGui::Selectable(uniformTypeName.c_str()))
                continue;
            if (selectedType == uniform->type())
                continue;
            typeChanged = true;
            // Deferred, as changing the type of a sampler or image uniform
            // with a resource deletes its resolution uniform from the very
            // uniforms vector this row's caller is iterating over
            deferredActionBuffer.add
            (
                [&uniform, selectedType, this]()
                {
                    uniform->setType(selectedType);
                    updateLayersDueToUniformTypeOrNameChanged
                    (
                        uniform,
                        true // Recompile shaders automatically on type change
                    );
                }
            );
        }
        ImGui::EndCombo();
    }
    END_COLUMN(column)

    START_COLUMN(column) // Bounds column ------------------------------------------
    bool boundsChanged(false);
    glm::vec2& bounds = uniform->gui.bounds;
    if (uniform->gui.showBounds)
        boundsChanged = uniform->renderEditBoundsButtonGui(true);
    END_COLUMN(column)

    START_COLUMN(column) // Value column ---------------------------------------
    switch(uniform->type())
    {
        case vir::Uniform::Type::Bool :
        {
            auto value = uniform->getValue<bool>();
            if (ImGui::Button((value) ? "true" : "false", ImVec2(-1, 0)))
            {
                value = !value;
                uniform->setValue(value, Type::Bool);
                if (named)
                {
                    uniform->markForSubmissionToAllClientBuffers();
                    su.iUserAction = true;
                    su.toggles.updateDataRangeII = true;
                }
            }
            break;
        }
        case vir::Uniform::Type::UInt : //-------------------------
        {
            auto value = uniform->getValue<uint32_t>();
            value = std::max(value, (uint32_t)0);
            if (!boundsChanged)
            {
                bounds.x = std::min((float)value, bounds.x);
                bounds.y = std::max((float)value, bounds.y);
            }
            bool input = ImGui::SliderInt
            (
                "##uniformSliderInt", 
                (int*)&value, 
                (int)(bounds.x),
                (int)(bounds.y)
            );
            if (input || boundsChanged)
            {
                value = std::max(value, (uint32_t)0);
                if (boundsChanged)
                {
                    value = std::max((float)value, bounds.x);
                    value = std::min((float)value, bounds.y);
                }
                uniform->setValue(value, Type::UInt);
                if (named)
                {
                    uniform->markForSubmissionToAllClientBuffers();
                    su.iUserAction = true;
                    su.toggles.updateDataRangeII = true;
                }
            }
            break;
        }
        case vir::Uniform::Type::Int : //--------------------------
        {
            auto value = uniform->getValue<int>();
            if (!boundsChanged)
            {
                bounds.x = std::min((float)value, bounds.x);
                bounds.y = std::max((float)value, bounds.y);
            }
            if 
            (
                ImGui::SliderInt
                (
                    "##iSlider", 
                    &value, 
                    (int)(bounds.x),
                    (int)(bounds.y)
                ) || boundsChanged
            )
            {
                if (boundsChanged)
                {
                    value = std::max((float)value, bounds.x);
                    value = std::min((float)value, bounds.y);
                }
                uniform->setValue(value, Type::Int);
                if (named)
                {
                    uniform->markForSubmissionToAllClientBuffers();
                    su.iUserAction = true;
                    su.toggles.updateDataRangeII = true;
                }
            }
            break;
        }
        case vir::Uniform::Type::Int2 : //-------------------------
        {
            auto value = uniform->getValue<glm::ivec2>();
            if (!boundsChanged)
            {
                bounds.x = std::min(value.x, (int)bounds.x);
                bounds.x = std::min(value.y, (int)bounds.x);
                bounds.y = std::max(value.x, (int)bounds.y);
                bounds.y = std::max(value.y, (int)bounds.y);
            }
            bool input(false);
            {
                ImGui::SmallButton(ICON_FA_MOUSE_POINTER); 
                ImGui::SameLine();
                if (ImGui::IsItemActive())
                {
                    ImGui::GetForegroundDrawList()->AddLine
                    (
                        ImGui::GetIO().MouseClickedPos[0], 
                        ImGui::GetIO().MousePos, 
                        ImGui::GetColorU32(ImGuiCol_Button), 
                        4.0f
                    );
                    ImVec2 delta = ImGui::GetMouseDragDelta(0, 0.0f);
                    delta.y = -delta.y;
                    auto monitor = 
                        vir::Window::instance()->
                        primaryMonitorResolution();
                    int maxRes = std::max(monitor.x, monitor.y);
                    bounds.x = std::min(bounds.x, -bounds.y);
                    bounds.y = std::max(-bounds.x, bounds.y);
                    auto valuei0 = uniform->getCache<glm::ivec2>();
                    value.x = valuei0.x + 
                        (float)(10.f*delta.x*uniform->gui.dragStep)/maxRes;
                    value.y = valuei0.y + 
                        (float)(10.f*delta.y*uniform->gui.dragStep)/maxRes;
                    input = true;
                }
                else
                    uniform->setCache<glm::ivec2>(value);
                bool input2 = ImGui::SliderInt2
                (
                    "##i2Slider", 
                    glm::value_ptr(value), 
                    bounds.x,
                    bounds.y
                );
                input = input || input2;
            }
            if (input || boundsChanged)
            {
                if (boundsChanged)
                {
                    value.x = std::max(value.x, (int)bounds.x);
                    value.x = std::min(value.x, (int)bounds.y);
                    value.y = std::max(value.y, (int)bounds.x);
                    value.y = std::min(value.y, (int)bounds.y);
                }
                uniform->setValue(value, Type::Int2);
                if (named)
                {
                    uniform->markForSubmissionToAllClientBuffers();
                    su.iUserAction = true;
                    su.toggles.updateDataRangeII = true;
                }
            }
            break;
        }
        case vir::Uniform::Type::Int3 : //-------------------------
        {
            auto value = uniform->getValue<glm::ivec3>();
            if (!boundsChanged)
            {
                bounds.x = std::min(value.x, (int)bounds.x);
                bounds.x = std::min(value.y, (int)bounds.x);
                bounds.x = std::min(value.z, (int)bounds.x);
                bounds.y = std::max(value.x, (int)bounds.y);
                bounds.y = std::max(value.y, (int)bounds.y);
                bounds.y = std::max(value.z, (int)bounds.y);
            }
            if 
            (
                ImGui::SliderInt3
                (
                    "##i3Slider", 
                    glm::value_ptr(value), 
                    bounds.x,
                    bounds.y
                )
            )
            {
                if (boundsChanged)
                {
                    value.x = std::max(value.x, (int)bounds.x);
                    value.x = std::min(value.x, (int)bounds.y);
                    value.y = std::max(value.y, (int)bounds.x);
                    value.y = std::min(value.y, (int)bounds.y);
                    value.z = std::max(value.z, (int)bounds.x);
                    value.z = std::min(value.z, (int)bounds.y);
                }
                uniform->setValue(value, Type::Int3);
                if (named)
                {
                    uniform->markForSubmissionToAllClientBuffers();
                    su.iUserAction = true;
                    su.toggles.updateDataRangeII = true;
                }
            }
            break;
        }
        case vir::Uniform::Type::Int4 : //-------------------------
        {
            auto value = uniform->getValue<glm::ivec4>();
            if (!boundsChanged)
            {
                bounds.x = std::min(value.x, (int)bounds.x);
                bounds.x = std::min(value.y, (int)bounds.x);
                bounds.x = std::min(value.z, (int)bounds.x);
                bounds.x = std::min(value.w, (int)bounds.x);
                bounds.y = std::max(value.x, (int)bounds.y);
                bounds.y = std::max(value.y, (int)bounds.y);
                bounds.y = std::max(value.z, (int)bounds.y);
                bounds.y = std::max(value.w, (int)bounds.y);
            }
            if 
            (
                ImGui::SliderInt4
                (
                    "##i4Slider", 
                    glm::value_ptr(value), 
                    bounds.x,
                    bounds.y
                )
            )
            {
                if (boundsChanged)
                {
                    value.x = std::max(value.x, (int)bounds.x);
                    value.x = std::min(value.x, (int)bounds.y);
                    value.y = std::max(value.y, (int)bounds.x);
                    value.y = std::min(value.y, (int)bounds.y);
                    value.z = std::max(value.z, (int)bounds.x);
                    value.z = std::min(value.z, (int)bounds.y);
                    value.w = std::max(value.z, (int)bounds.x);
                    value.w = std::min(value.z, (int)bounds.y);
                }
                uniform->setValue(value, Type::Int4);
                if (named)
                {
                    uniform->markForSubmissionToAllClientBuffers();
                    su.iUserAction = true;
                    su.toggles.updateDataRangeII = true;
                }
            }
            break;
        }
        case vir::Uniform::Type::Float : //------------------------
        {
            auto value = uniform->getValue<float>();
            if (!boundsChanged)
            {
                bounds.x = std::min(value, bounds.x);
                bounds.y = std::max(value, bounds.y);
            }
            bool input(false);
            if 
            (
                uniform->managedType == 
                    Uniform::ManagedType::LayerAspectRatio
            )
                ImGui::Text("%.3f", value);
            else
            {
                if (ImGui::SmallButton(uniform->isLogarithmic?"log":"lin"))
                    uniform->isLogarithmic = !uniform->isLogarithmic;
                if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
                {
                    ImGui::Text
                    ( 
                        uniform->isLogarithmic ?
                        "Switch slider to linear scale" : 
                        "Switch slider to logarithmic scale"
                    );
                    ImGui::EndTooltip();
                }
                ImGui::SameLine();
                ImGuiSliderFlags flags = 0;
                std::string format;
                if (uniform->isLogarithmic)
                {
                    ImGui::PushDragSliderLogZeroForScientificNotation
                    (
                        uniform->gui.logarithmicZero
                    );
                    format = "%.3e";
                    flags = ImGuiSliderFlags_Logarithmic;
                } 
                else
                    format = Helpers::getFormat(value);
                input = ImGui::SliderFloat
                (
                    "##fSlider", 
                    &value, 
                    bounds.x,
                    bounds.y,
                    format.c_str(),
                    flags
                );
                if (uniform->isLogarithmic)
                    ImGui::PopDragSliderLogZeroForScientificNotation();
            }
            if (input || boundsChanged)
            {
                if (boundsChanged)
                {
                    value = std::max(value, bounds.x);
                    value = std::min(value, bounds.y);
                }
                uniform->setValue(value, Type::Float);
                if (named)
                {                                                              
                    uniform->markForSubmissionToAllClientBuffers();
                    su.iUserAction = true;
                    su.toggles.updateDataRangeII = true;
                }
            }
            break;
        }
        case vir::Uniform::Type::Float2 : //-----------------------
        {
            auto value = uniform->getValue<glm::vec2>();
            if (!boundsChanged)
            {
                bounds.x = std::min(value.x, bounds.x);
                bounds.x = std::min(value.y, bounds.x);
                bounds.y = std::max(value.x, bounds.y);
                bounds.y = std::max(value.y, bounds.y);
            }
            bool input(false);
            if 
            (
                uniform->managedType == 
                    Uniform::ManagedType::LayerResolution || 
                uniform->managedType == 
                    Uniform::ManagedType::ResourceResolution 
            )
            {
                auto value = uniform->getValue<glm::vec2>();
                ImGui::Text
                (
                    "%d x %d",
                    (int)value.x, (int)value.y
                );
            }
            else 
            {
                ImGui::SmallButton(ICON_FA_MOUSE_POINTER); 
                ImGui::SameLine();
                if (ImGui::IsItemActive())
                {
                    ImGui::GetForegroundDrawList()->AddLine
                    (
                        ImGui::GetIO().MouseClickedPos[0], 
                        ImGui::GetIO().MousePos, 
                        ImGui::GetColorU32(ImGuiCol_Button), 
                        4.0f
                    );
                    ImVec2 delta = ImGui::GetMouseDragDelta(0, 0.0f);
                    delta.y = -delta.y;
                    auto monitor = 
                        vir::Window::instance()->
                        primaryMonitorResolution();
                    int maxRes = std::max(monitor.x, monitor.y);
                    bounds.x = std::min(bounds.x, -bounds.y);
                    bounds.y = std::max(-bounds.x, bounds.y);
                    auto valuef0 = uniform->getCache<glm::vec2>();
                    value.x = valuef0.x + 
                        (float)(10.f*delta.x*uniform->gui.dragStep)/maxRes;
                    value.y = valuef0.y + 
                        (float)(10.f*delta.y*uniform->gui.dragStep)/maxRes;
                    input = true;
                }
                else
                    uniform->setCache<glm::vec2>(value);
                std::string format = Helpers::getFormat(value);
                bool input2 = ImGui::SliderFloat2
                (
                    "##f2Slider", 
                    glm::value_ptr(value), 
                    bounds.x,
                    bounds.y,
                    format.c_str()
                );
                input = input || input2;
            }
            if (input || boundsChanged)
            {
                if (boundsChanged)
                {
                    value.x = std::max(value.x, bounds.x);
                    value.x = std::min(value.x, bounds.y);
                    value.y = std::max(value.y, bounds.x);
                    value.y = std::min(value.y, bounds.y);
                }
                uniform->setValue(value, Type::Float2);
                if (named)
                {
                    uniform->markForSubmissionToAllClientBuffers();
                    su.iUserAction = true;
                    su.toggles.updateDataRangeII = true;
                }
            }
            break;
        }
        case vir::Uniform::Type::Float3 : //-----------------------
        {
            auto value = uniform->getValue<glm::vec3>();
            if (!boundsChanged)
            {
                bounds.x = std::min(value.x, bounds.x);
                bounds.x = std::min(value.y, bounds.x);
                bounds.x = std::min(value.z, bounds.x);
                bounds.y = std::max(value.x, bounds.y);
                bounds.y = std::max(value.y, bounds.y);
                bounds.y = std::max(value.z, bounds.y);
            }
            bool colorPicker(false);
            if 
            (
                ImGui::SmallButton
                (
                    uniform->gui.usesColorPicker ? 
                    ICON_FA_SLIDERS_H : 
                    ICON_FA_PAINT_BRUSH
                )
            )
                uniform->gui.usesColorPicker = 
                    !uniform->gui.usesColorPicker;
            ImGui::SameLine();
            colorPicker = uniform->gui.usesColorPicker;
            if (!colorPicker)
            {
                uniform->gui.showBounds = true;
                std::string format = Helpers::getFormat(value);
                if 
                (
                    ImGui::SliderFloat3
                    (
                        "##f3Slider", 
                        glm::value_ptr(value), 
                        bounds.x,
                        bounds.y,
                        format.c_str()
                    ) || boundsChanged
                )
                {
                    if (boundsChanged)
                    {
                        value.x = std::max(value.x, bounds.x);
                        value.x = std::min(value.x, bounds.y);
                        value.y = std::max(value.y, bounds.x);
                        value.y = std::min(value.y, bounds.y);
                        value.z = std::max(value.z, bounds.x);
                        value.z = std::min(value.z, bounds.y);
                    }
                    uniform->setValue(value, Type::Float3);
                    if (named)
                    {
                        uniform->markForSubmissionToAllClientBuffers();
                        su.iUserAction = true;
                        su.toggles.updateDataRangeII = true;
                    }
                }
            }
            else
            {
                uniform->gui.showBounds = false;
                if 
                (
                    ImGui::ColorEdit3
                    (
                        "##uniformColorEdit3", 
                        glm::value_ptr(value)
                    )
                )
                {
                    bounds.x = 0.0;
                    bounds.y = 1.0;
                    uniform->setValue(value, Type::Float3);
                    if (named)
                    {
                        uniform->markForSubmissionToAllClientBuffers();
                        su.iUserAction = true;
                        su.toggles.updateDataRangeII = true;
                    }
                }
            }
            break;
        }
        case vir::Uniform::Type::Float4 : //-----------------------
        {
            auto value = uniform->getValue<glm::vec4>();
            if (!boundsChanged)
            {
                bounds.x = std::min(value.x, bounds.x);
                bounds.x = std::min(value.y, bounds.x);
                bounds.x = std::min(value.z, bounds.x);
                bounds.x = std::min(value.w, bounds.x);
                bounds.y = std::max(value.x, bounds.y);
                bounds.y = std::max(value.y, bounds.y);
                bounds.y = std::max(value.z, bounds.y);
                bounds.y = std::max(value.w, bounds.y);
            }
            bool colorPicker(false);
            if 
            (
                ImGui::SmallButton
                (
                    uniform->gui.usesColorPicker ? 
                    ICON_FA_SLIDERS_H : 
                    ICON_FA_PAINT_BRUSH
                )
            )
                uniform->gui.usesColorPicker = 
                    !uniform->gui.usesColorPicker;
            ImGui::SameLine();
            colorPicker = uniform->gui.usesColorPicker;
            if (!colorPicker)
            {
                uniform->gui.showBounds = true;
                std::string format = Helpers::getFormat(value);
                if 
                (
                    ImGui::SliderFloat4
                    (
                        "##f4Slider", 
                        glm::value_ptr(value), 
                        bounds.x,
                        bounds.y,
                        format.c_str()
                    ) || boundsChanged
                )
                {
                    if (boundsChanged)
                    {
                        value.x = std::max(value.x, bounds.x);
                        value.x = std::min(value.x, bounds.y);
                        value.y = std::max(value.y, bounds.x);
                        value.y = std::min(value.y, bounds.y);
                        value.z = std::max(value.z, bounds.x);
                        value.z = std::min(value.z, bounds.y);
                        value.w = std::max(value.w, bounds.x);
                        value.w = std::min(value.w, bounds.y);
                    }
                    uniform->setValue(value, Type::Float4);
                    if (named)
                    {
                        uniform->markForSubmissionToAllClientBuffers();
                        su.iUserAction = true;
                        su.toggles.updateDataRangeII = true;
                    }
                }
            }
            else
            {
                if (uniform->gui.showBounds)
                    uniform->gui.showBounds = false;
                if 
                (
                    ImGui::ColorEdit4
                    (
                        "##uniformColorEdit4", 
                        glm::value_ptr(value)
                    )
                )
                {
                    bounds.x = 0.0;
                    bounds.y = 1.0;
                    uniform->setValue(value, Type::Float4);
                    if (named)
                    {
                        uniform->markForSubmissionToAllClientBuffers();
                        su.iUserAction = true;
                        su.toggles.updateDataRangeII = true;
                    }
                }
            }
            break;
        }

        case vir::Uniform::Type::Sampler2D :
        case vir::Uniform::Type::Image2D :
        {
            auto resource = 
                uniform->getValuePtr<Resource>();
            std::string name
            (
                (resource != nullptr) ? resource->name() : ""
            );
            if (ImGui::BeginCombo("##tx2DSelector", name.c_str()))
            {
                for (UPtr<Resource>& r : resources)
                {
                    if 
                    (
                        r->type() != Resource::Type::Texture2D &&
                        r->type() != Resource::Type::AnimatedTexture2D &&
                        r->type() != Resource::Type::Framebuffer
                    )
                        continue;
                    if (ImGui::Selectable(r->name().c_str()))
                        assignResourceToUniform(r, uniform);
                }
                ImGui::EndCombo();
            }
            break;
        }
        case vir::Uniform::Type::Sampler3D :
        case vir::Uniform::Type::Image3D :
        {
            auto resource = 
                uniform->getValuePtr<Resource>();
            std::string name
            (
                (resource != nullptr) ? resource->name() : ""
            );
            if (ImGui::BeginCombo("##tx3DSelector", name.c_str()))
            {
                for (auto& r : resources)
                {
                    if (r->type() != Resource::Type::Texture3D)
                        continue;
                    if (ImGui::Selectable(r->name().c_str()))
                        assignResourceToUniform(r, uniform);
                }
                ImGui::EndCombo();
            }
            break;
        }
        case vir::Uniform::Type::SamplerCube :
        case vir::Uniform::Type::ImageCube :
        {
            auto resource = 
                uniform->getValuePtr<Resource>();
            std::string name
            (
                (resource != nullptr) ? resource->name() : ""
            );
            if (ImGui::BeginCombo("##cmSelector", name.c_str()))
            {
                for (auto& r : resources)
                {
                    if (r->type() != Resource::Type::Cubemap)
                        continue;
                    if (ImGui::Selectable(r->name().c_str()))
                        assignResourceToUniform(r, uniform);
                }
                ImGui::EndCombo();
            }
            break;
        }
        default:
            break;
    }

    END_COLUMN(column)
    
    END_ROW(row)

    return typeChanged;
    
}; // End of renderUniform

}
