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
#include "shaderthing/include/examples.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/shareduniforms.h"
#include "shaderthing/include/version.h"

namespace ShaderThing
{

void App::renderWindowPropertiesMenuGui()
{
    if (ImGui::BeginMenu("Window", !vir::Window::instance()->iconified()))
    {
        auto& su = *(sharedUniforms);
        ImGui::Text("Resolution         ");
        ImGui::SameLine();
        ImGui::PushItemWidth(8.0*ImGui::GetFontSize());
        glm::ivec2 resolution(su.iResolution);
        if 
        (
            ImGui::InputInt2
            (
                "##windowResolution", 
                glm::value_ptr(resolution)
            )
        )
            setWindowResolution(resolution,false);
        ImGui::PopItemWidth();
        auto window = vir::Window::instance();
        ImGui::Text("VSync              ");
        ImGui::SameLine();
        if 
        (
            ImGui::Checkbox
            (
                "##windowVSync", 
                &renderState.isVSyncEnabled
            ) &&
            !exportState.isActive // Otherwise, applied by endExport
        )
            window->setVSync(renderState.isVSyncEnabled);

        ImGui::Text("GUI fps multiplier ");
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
        {
            ImGui::Text(
R"(Frame rate multiplier of the graphical user interface (GUI). By default, the 
GUI frame rate is tied to the shader rendering frame rate in the main window. 
When rendering computationally intensive shaders, the GUI frame rate is affected
as well, resulting in a worsened user experience. Set this multiplier to values
larger than one to recover the GUI frame rate, at the expense, however, of a
further reduction of the shader rendering frame rate)");
            ImGui::EndTooltip();
        }
        ImGui::SameLine();
        ImGui::PushItemWidth(8.f*ImGui::GetFontSize());
        int nRenderingTiles = 
            renderState.nTilesRequested > 0 ?
            renderState.nTilesRequested :
            renderState.nTiles;
        if (renderState.isPaused)
            ImGui::BeginDisabled();
        if (ImGui::InputInt("##nRenderingTiles", &nRenderingTiles))
        {
            setRenderingTiles(nRenderingTiles);
        }
        if (renderState.isPaused)
            ImGui::EndDisabled();
        
        ImGui::Text("Pause render below ");
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
        {
            ImGui::Text(
R"(Frame rate of the graphical user interface (GUI) below which shader rendering
is paused, to prevent e.g., making the app unresponsive should the shader(s) be 
accidentally made too computationally intensive. This feature is disabled during 
project exports)");
            ImGui::EndTooltip();
        }
        ImGui::SameLine();
        ImGui::PushItemWidth(5.0*ImGui::GetFontSize());
        if 
        (
            ImGui::InputFloat
            (
                "##maxLowFps", 
                &renderState.lowerFpsLimit, 
                0.f, 
                0.f, 
                "%.1f"
            )
        )
            renderState.lowerFpsLimit = 
                std::max(renderState.lowerFpsLimit, 0.f);
        ImGui::SameLine();
        ImGui::PopItemWidth();
        ImGui::Text("fps");

        if 
        (
            ImGui::Button
            (
                !renderState.isPaused ? 
                "Pause rendering" : "Resume rendering", 
                ImVec2(-1, 0)
            )
        )
            toggleRenderingPaused(false);

        if (ImGui::Button("Capture mouse cursor", ImVec2(-1, 0)))
            setMouseCaptured(true);

        ImGui::EndMenu();
    }
}

//----------------------------------------------------------------------------//

void App::renderShaderLanguangeExtensionsMenuGui()
{
    if (ImGui::BeginMenu("OpenGL extensions"))
    {
        float fontSize(ImGui::GetFontSize());
        float textWidth(40.0f*fontSize);
        float vSpace = .25*ImGui::GetTextLineHeightWithSpacing();
        ImGui::PushTextWrapPos(ImGui::GetCursorPos().x+textWidth);
        ImGui::Text(
"List of all OpenGL extensions supported by your system. To enable or disable "
"an extension, click on its checkbox. Please note that: ");
        ImGui::Dummy(ImVec2(-1, vSpace));
        ImGui::Bullet();ImGui::Text(
"some of the listed extensions may only affect the back-end API and not expose "
"new features at the GLSL level;");
        ImGui::Dummy(ImVec2(-1, vSpace));
        ImGui::Bullet();ImGui::Text(
"some of the listed extensions may expose new features at the GLSL level, but "
"not at the fragment shader stage level, which is the only stage over which "
"ShaderThing gives you control;");
        ImGui::Dummy(ImVec2(-1, vSpace));
        ImGui::Bullet();ImGui::Text(
"some of the listed extensions may already be enabled by default by your current "
"context (%s), yet their status is never correctly reported and there is no "
"possibility of disabling them: enabling/disabling such extensions from here is "
"inconsequential.", 
        vir::Window::instance()->context()->name().c_str());
        ImGui::Dummy(ImVec2(-1, vSpace));
        ImGui::Text(
"The previously listed issues are due to the impossibility to query the "
"graphics driver for detailed extension status information. The user is "
"directed to the KhronosOpenGL Registry for further information regarding "
"specific extensions");
        ImGui::Separator();
        ImGui::Dummy(ImVec2(-1, vSpace));

        static std::string filter = "";
        static bool caseSensitive = false;
        const auto& supportedExtensions = 
            vir::Window::instance()->context()->supportedExtensions();
        static std::vector<std::string> filteredExtensions = 
            supportedExtensions;

        ImGui::Text("Filter extensions by name");
        ImGui::SameLine();
        bool caseSensitiveChanged = false;
        if 
        (
            ImGui::SmallButton
            (
                caseSensitive ? ICON_FA_CHECK " Aa" : ICON_FA_BAN " Aa"
            )
        )
        {
            caseSensitive = !caseSensitive;
            caseSensitiveChanged = true;
        }
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
        {
            if (caseSensitive)
                ImGui::Text("Filter is case-sensitive");
            else
                ImGui::Text("Filter is not case-sensitive");
            ImGui::EndTooltip();
        }
        ImGui::SameLine();
        ImGui::PushItemWidth(-1);
        if 
        (
            ImGui::InputText("##extensionFilter", &filter) || 
            caseSensitiveChanged
        )
        {
            filteredExtensions.clear();
            if (filter.size() > 0)
            {
                std::string lFilter = filter;
                if (!caseSensitive)
                    std::transform
                    (
                        lFilter.begin(), 
                        lFilter.end(), 
                        lFilter.begin(), 
                        ::tolower
                    );
                for (const auto& extension : supportedExtensions)
                {
                    std::string lExtension = extension;
                    if (!caseSensitive)
                        std::transform
                        (
                            lExtension.begin(), 
                            lExtension.end(), 
                            lExtension.begin(), 
                            ::tolower
                        );
                    if (lExtension.find(lFilter) != std::string::npos)
                        filteredExtensions.push_back(extension);
                }
            }
            else
                filteredExtensions = supportedExtensions;
        }
        ImGui::PopItemWidth();
        ImGui::PopTextWrapPos();
        ImGui::BeginChild
        (
            "##graphicsContextExtensionManager", 
            ImVec2(0, 12*4*vSpace),
            true
        );
        
        int id = 0;
        for (auto extension : filteredExtensions)
        {
            bool status = 
                vir::Shader::
                isExtensionInCurrentContextShadingLanguageDirectives
                (
                    extension
                );
            ImGui::PushID(id++);
            if (ImGui::Checkbox("##extensionStatus", &status))
            {
                vir::Shader::
                setExtensionStatusInCurrentContextShadingLanguageDirectives
                (
                    extension, status
                );
                for (auto& layer : layers)
                    layer->compileShader();
            }
            ImGui::PopID();
            ImGui::SameLine();
            ImGui::Text(extension.c_str());
        }
        ImGui::EndChild();
        ImGui::EndMenu();
    }
}

//----------------------------------------------------------------------------//

void App::renderFontPreferencesMenuGui()
{
    if (ImGui::BeginMenu("Font"))
    {
        ImGui::Text("%s", "Scale            ");
        ImGui::SameLine();
        ImGui::PushItemWidth(4.f*ImGui::GetFontSize());
        ImGui::DragFloat
        (
            "##fontScale",
            font_.scale,
            0.005f,
            0.5f,
            1.0f,
            "%.1f"
        );
        ImGui::PopItemWidth();
        ImGui::Text("%s", "Legacy rendering ");
        ImGui::SameLine();
        ImGui::Checkbox
        (
            "##fontLegacyRendering",
            &font_.isLegacyRenderingEnabled
        );
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip())
        {
            ImGui::Text
            (
R"(If enabled, text and shapes are rendered as in
ShaderThing 1.x: text is rasterized at full size and
scaled down to the UI scale, which looks softer, and
the edges of shapes such as text selections and cursors
are not anti-aliased)"
            );
            ImGui::EndTooltip();
        }
        ImGui::Separator();
        if (ImGui::BeginMenu("Load character sets"))
        {
            bool alwaysBuiltSet(true);
            
            ImGui::Text("%s", "Latin            ");
            ImGui::SameLine();
            ImGui::BeginDisabled();
            ImGui::Checkbox("##loadLatin", &alwaysBuiltSet);
            ImGui::EndDisabled();

            ImGui::Text("%s", "Cyrillic         ");
            ImGui::SameLine();
            ImGui::BeginDisabled();
            ImGui::Checkbox("##loadCyrillic", &alwaysBuiltSet);
            ImGui::EndDisabled();

            ImGui::Text("%s", "Greek            ");
            ImGui::SameLine();
            ImGui::BeginDisabled();
            ImGui::Checkbox("##loadGreek", &alwaysBuiltSet);
            ImGui::EndDisabled();

            // Droid Sans Fallback provides both the Japanese and the
            // simplified Chinese characters. Since ImGui 1.92, glyph ranges are
            // ignored and any character of a font is loaded on demand, so the
            // font is merged only once, which loads both character sets
            auto loadDroidSansFallback = [this]()
            {
                auto& io = ImGui::GetIO();
                io.Fonts->AddFontFromMemoryCompressedTTF
                (
                    (void*)ByteData::Font::DroidSansFallbackData,
                    ByteData::Font::DroidSansFallbackSize,
                    36.5,
                    &font_.imFontConfig
                );
                font_.isJapaneseLoaded = true;
                font_.isSimplifiedChineseLoaded = true;
            };

            ImGui::Text("%s", "Japanese         ");
            ImGui::SameLine();
            bool japaneseDisabled = font_.isJapaneseLoaded;
            if (japaneseDisabled)
                ImGui::BeginDisabled();
            if (ImGui::Checkbox("##loadJapanese", &font_.isJapaneseLoaded))
                deferredActionBuffer.add(loadDroidSansFallback);
            if (japaneseDisabled)
                ImGui::EndDisabled();

            ImGui::Text("%s", "Chinese (simpl.) ");
            ImGui::SameLine();
            bool simplifiedChineseDisabled = font_.isSimplifiedChineseLoaded;
            if (simplifiedChineseDisabled)
                ImGui::BeginDisabled();
            if 
            (
                ImGui::Checkbox
                (
                    "##loadSimplifiedChinese", 
                    &font_.isSimplifiedChineseLoaded
                )
            )
                deferredActionBuffer.add(loadDroidSansFallback);
            if (simplifiedChineseDisabled)
                ImGui::EndDisabled();

            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }
}

//----------------------------------------------------------------------------//

void App::renderAutoSavePreferencesMenuGui()
{
    if (ImGui::BeginMenu("Auto-save"))
    {
        bool canBeEnabled = project_.filepath.size() > 0;
        if (!canBeEnabled)
            ImGui::BeginDisabled();
        ImGui::Text("Enabled  ");
        ImGui::SameLine();
        if (!canBeEnabled)
        {
            bool flag(false);
            ImGui::Checkbox("##checkAutoSave", &flag);
            if 
            (
                !canBeEnabled && 
                ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && 
                ImGui::BeginTooltip()
            )
            {
                ImGui::EndDisabled();
                ImGui::Text
                (
R"(The auto-save feature can be enabled only once the
project has been manually saved for the first time)"
                );
                ImGui::BeginDisabled();
                ImGui::EndTooltip();
            }
        }
        else
            ImGui::Checkbox("##checkAutoSave", &project_.isAutoSaveEnabled);
        if (canBeEnabled && !project_.isAutoSaveEnabled)
            ImGui::BeginDisabled();
        ImGui::Text("Interval ");
        ImGui::SameLine();
        static int index(1);
        static float intervals[5] {.5f, 1.f, 2.f, 5.f, 10.f};
        if (int(intervals[index]*60) != int(project_.autoSaveInterval))
        {
            for (index=0; index<5; index++)
            {
                if (project_.autoSaveInterval <= intervals[index]*60.f)
                    break;
            }
        }
        if (ImGui::SmallButton(ICON_FA_MINUS))
            index = std::max(index-1, 0);
        ImGui::SameLine();
        if (ImGui::SmallButton(ICON_FA_PLUS))
            index = std::min(index+1, 4);
        ImGui::SameLine();
        if (index == 0)
            ImGui::Text("30 sec");
        else
            ImGui::Text("%d min", int(intervals[index]));
        project_.autoSaveInterval = intervals[index]*60.f;
        if (!canBeEnabled || !project_.isAutoSaveEnabled)
            ImGui::EndDisabled();
        ImGui::EndMenu();
    }
}

//----------------------------------------------------------------------------//

void App::renderExamplesMenuGui()
{
    // Loading an example would interfere with an ongoing export
    if (ImGui::BeginMenu("Examples", !exportState.isActive))
    {
        bool loadExampleConfirmation = false;
        static const std::string* preSelection = nullptr;
        ImGui::Text
        (
R"(This is a collection of built-in project examples which 
can be freely loaded, edited and used for learning 
purposes or as starting points for other projects)"
        );
        ImGui::Separator();

        int id = 0;

        //--------------------------------- Bloom
        ImGui::PushID(id++);
        static std::string errorMessage;
        static auto canRunOnDeviceInUse = []() -> bool
        {
            auto nativeBloom = vir::Bloomer::create();
            bool result = nativeBloom->canRunOnDeviceInUse();
            errorMessage = std::string(nativeBloom->errorMessage());
            return result;
        };
        static bool bloom(canRunOnDeviceInUse());
        if (!bloom)
            ImGui::BeginDisabled();
        if (ImGui::Button("Load"))
        {
            loadExampleConfirmation = true;
            preSelection = &Examples::bloom;
        }
        if (!bloom)
        {
            ImGui::EndDisabled();
            if 
            (
                ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && 
                ImGui::BeginTooltip()
            )
            {
                ImGui::Text(errorMessage.c_str());
                ImGui::EndTooltip();
            }
        }
        ImGui::PopID();
        ImGui::SameLine();
        ImGui::Text("Bloom (post-processing effect)");
        
        //--------------------------------- Ray marching
        ImGui::PushID(id++);
        if (ImGui::Button("Load"))
        {
            loadExampleConfirmation = true;
            preSelection = &Examples::rayMarching;
        }
        ImGui::PopID();
        ImGui::SameLine();
        ImGui::Text("Ray marcher (basic)");

        //--------------------------------- Path marching
        ImGui::PushID(id++);
        if (ImGui::Button("Load"))
        {
            loadExampleConfirmation = true;
            preSelection = &Examples::pathMarching;
        }
        ImGui::PopID();
        ImGui::SameLine();
        ImGui::Text("Monte Carlo path marcher (advanced)");

        //----------------------------------------------------------------------
        if (loadExampleConfirmation)
            ImGui::OpenPopup("Load example project confirmation");
        if 
        (
            ImGui::BeginPopupModal
            (
                "Load example project confirmation", 
                nullptr, 
                ImGuiWindowFlags_NoResize
            )
        )
        {
            Helpers::dimPopupParentWindow();
            ImGui::Text("Are you sure you want to load the selected project?");
            ImGui::Text("Any unsaved edits to the current project will be lost!");
            if (ImGui::Button("Confirm"))
            {
                auto selection = preSelection;
                deferredActionBuffer.add
                (
                    [selection, this]()
                    {
                        project_.forceSaveAs = true;
                        project_.filepath = Project{}.filepath;
                        project_.filename = Project{}.filename;
                        loadFrom(*selection, true);
                    }
                );
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
            {
                preSelection = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::EndMenu();
    }
}

//----------------------------------------------------------------------------//

void App::renderAboutShaderThingMenuGui()
{
    if (ImGui::BeginMenu("About ShaderThing"))
    {
        float fontSize(ImGui::GetFontSize());
        float textWidth(40.0f*fontSize);
        float vSpace = .25*ImGui::GetTextLineHeightWithSpacing();
        ImGui::PushTextWrapPos(ImGui::GetCursorPos().x+textWidth);

        //----------------------------------------------------------------------
        static std::string nameAndVersion
        (
            "ShaderThing - v"+
            std::to_string(VERSION_MAJOR)+"."+
            std::to_string(VERSION_MINOR)+"."+
            std::to_string(VERSION_PATCH)
        );
        ImGui::Text(nameAndVersion.c_str());
        ImGui::Dummy({-1, vSpace});

        //----------------------------------------------------------------------
        ImGui::SeparatorText("Information");
        auto pos0 = ImGui::GetCursorPos();
        ImGui::Text(
                            // Stefan Radman, nuclear engineer, PhD
"ShaderThing is developed by                                     . " 
"It is primarily an exploratory project, born organically out of the author's "
"desire to deepen his knowledge of OpenGL and shader programming by designing "
"a tool for tinkering with computer graphics.");
        auto pos1 = ImGui::GetCursorPos();
        pos0.x += ImGui::CalcTextSize("ShaderThing is developed by ").x;
        ImGui::SetCursorPos(pos0);

        // One time initialization of formatted colored string
        static std::string colorChars
        (
            "qwertyuiopasdfghjklzxcvbnmQWERTYUIOPASDFGHJKLZXCVBNM"
        );
        static int nc = colorChars.size();
        static std::string virmodoetiae = "Stefan Radman, nuclear engineer, PhD";
        static int nv = virmodoetiae.size();
        static std::vector<std::pair<char, ImVec4>> colorDict(0);
        static std::string fancyVirmodoetiae("");
        if (fancyVirmodoetiae.size() == 0 || colorDict.size() == 0)
        {
            fancyVirmodoetiae.clear();
            colorDict.clear();
            for (int i=0; i < nv; i++)
            {
                char& colorChar = colorChars[i%nc];
                colorDict.emplace_back
                (
                    std::pair<char, ImVec4>
                    {
                        colorChar, 
                        ImVec4{1.f, 1.f, 1.f, 1.f}
                    }
                );
                fancyVirmodoetiae += "$";
                fancyVirmodoetiae += colorChar;
                fancyVirmodoetiae += virmodoetiae[i];
            }
        }

        // Time & position dependent color
        float time = vir::Window::instance()->time()->outerTime();
        for (int i=0; i < nv; i++)
        {
            colorDict[i].second =
                ImVec4
                {
                    .7f+.3f*glm::cos(6.283f*(i)/nv-4.f*time), 
                    .5f+.3f*glm::cos(6.283f*(i+float(nv)/3.f)/nv-4.f*time), 
                    .5f+.3f*glm::cos(6.283f*(i+float(2.f*nv)/3.f)/nv-4.f*time), 
                    1.f
                };
        }
        Helpers::oneLineColorfulText(fancyVirmodoetiae.c_str(), colorDict);

        static auto virmodoetiaeImage = 
            vir::TextureBuffer2D::create
            (
                ByteData::Image::virmodoetiaeData,
                ByteData::Image::virmodoetiaeSize
            );
        if 
        (
            ImGui::IsItemHovered() && 
            ImGui::BeginTooltip()
        )
        {
            ImGui::Image
            (
                (ImTextureID)(virmodoetiaeImage->id()), 
                {256,256}, 
                {0,1}, 
                {1,0}
            );
            ImGui::EndTooltip();
        }
        ImGui::SetCursorPos(pos1);
        ImGui::Dummy({-1, 4*vSpace});

        //----------------------------------------------------------------------
        ImGui::SeparatorText("License");
        ImGui::Text(
"Copyright © 2026 Stefan Radman (Стефан Радман, a.k.a., virmodoetiae)");
        ImGui::Dummy({-1, vSpace});
        ImGui::Text(
"This software is provided \"as-is\", without any express or implied warranty. "
"In no event will the author be held liable for any damages arising from the "
"use of this software.");
        ImGui::Dummy({-1, vSpace});
        ImGui::Text(
"Permission is granted to anyone to use this software for any purpose "
"(including commercial applications) that is not hereby prohibited, and to "
"alter it and redistribute it freely, subject to the following restrictions:");
        ImGui::Dummy({-1, vSpace});
        ImGui::Bullet(); ImGui::Text(
"This software, or any derivative works, must not be used to violate or "
"promote ideas that violate the sovereignty or the territorial integrity of "
"the Republic of Serbia. Furthermore, this software, or any derivative works, "
"must not be used to harm or defame or promote ideas that harm or defame the "
"Serbian nation. ");
        ImGui::Dummy({-1, vSpace});
        ImGui::Bullet(); ImGui::Text(
"The origin of this software must not be misrepresented; you must not claim "
"that you wrote the original software. If you use this software in a product, "
"an acknowledgment in the product documentation would be appreciated but is "
"not required.");
        ImGui::Dummy({-1, vSpace});
        ImGui::Bullet(); ImGui::Text(
"Altered source versions must be plainly marked as such, and must not be "
"misrepresented as being the original software.");
        ImGui::Dummy({-1, vSpace});
        ImGui::Bullet(); ImGui::Text(
"This notice may not be removed or altered from any source distribution.");
        ImGui::Dummy({-1, 4*vSpace});

        //--------------------------------------------------------------------------
        ImGui::SeparatorText("Acknowledgements");
        ImGui::Text(
"ShaderThing would have either taken much longer to come to its present state, "
"or it would have been impossible to develop, if it were not for the "
"availability of the following third-party libraries & projects:");
        ImGui::Dummy({-1, vSpace});

#define ACKNOWLEDGE(lib, linkChar, linkText)                                \
ImGui::Bullet();ImGui::Text(lib);ImGui::SameLine();ImGui::Text(linkChar);   \
if (ImGui::IsItemHovered() && ImGui::BeginTooltip()){                       \
    ImGui::Text(linkText);                                                  \
    ImGui::EndTooltip();}

        ACKNOWLEDGE(
"OpenGL (v3.3.0 through v4.6.0 supported)             ", "[D]", "Dynamically linked")
        ACKNOWLEDGE(
"GLAD - OpenGL loader, v0.1.36                        ", "[S]", "Statically linked")
        ACKNOWLEDGE(
"GLFW - Window & input management, v3.4               ", "[S]", "Statically linked")
        ACKNOWLEDGE(
"GLM - OpenGL mathematics, v0.9.9.8                   ", "[H]", "Header-only")
        ACKNOWLEDGE(
"Dear ImGui - Immediate mode GUI, v1.93.1-docking     ", "[S]", "Statically linked")
        ACKNOWLEDGE(
"ImGuiColorTextEdit - ImGui-based text editor (mod.)  ", "[S]", "Statically linked")
        ACKNOWLEDGE(
"PortableFileDialogs - Native OS dialogs, v1.00 (mod.)", "[S]", "Statically linked")
        ACKNOWLEDGE(
"STB - Image read/write operations, v2.28 & v1.16     ", "[H]", "Header-only")
        ACKNOWLEDGE(
"RapidJSON - JSON file read/write operations, v1.1.0  ", "[H]", "Header-only")
        ACKNOWLEDGE(
"BCDEC - BC-compressed image decompression, v0.985    ", "[H]", "Header-only")
        ACKNOWLEDGE(
"Zstandard - Lossless data compression, v1.5.7        ", "[S]", "Statically linked")
        ACKNOWLEDGE(
"gif-h - GIF encoder (LZW code adapted)               ", "[S]", "Statically linked")
        ACKNOWLEDGE(
"IconFontCppHeaders - Icon font C++ headers           ", "[H]", "Header-only")
        ACKNOWLEDGE(
"Font Awesome Free - Icon font, v5.15.4               ", "[E]", "Embedded")
        ACKNOWLEDGE(
"Cousine - Monospace font, v1.20                      ", "[E]", "Embedded")
        ACKNOWLEDGE(
"Droid Sans Fallback - CJK font, v2.55b               ", "[E]", "Embedded")
        ImGui::Dummy({-1, vSpace});
        ImGui::PopTextWrapPos();

        ImGui::EndMenu();
    }
}

//----------------------------------------------------------------------------//

void App::renderSystemInfoMenuGui()
{
    if (ImGui::BeginMenu("System info"))
    {
        ImGui::Text("%s", "Graphics card in use:");
        ImGui::SameLine();
        ImGui::Text
        (
            "%s", 
            vir::Renderer::instance()->
            deviceName().c_str()
        );
        ImGui::Text("%s", "Graphics context:    ");
        ImGui::SameLine();
        ImGui::Text
        (
            "%s", 
            vir::Window::instance()->
            context()->name().c_str()
        );
        ImGui::EndMenu();
    }
}

}
