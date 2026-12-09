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

#include "thirdparty/imgui/imgui.h"
#include "thirdparty/imgui/imgui_internal.h"

#include "vir/include/vir.h"

#include "shaderthing/include/app.h"
#include "shaderthing/include/coderepository.h"
#include "shaderthing/include/bytedata.h"
#include "shaderthing/include/filedialog.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/resource.h"
#include "shaderthing/include/sharedstorage.h"
#include "shaderthing/include/texteditor.h"

namespace ShaderThing
{

/*
╔════════════════════════════╗
║                            ║
║   █████╗ ██████╗ ██████╗   ║
║  ██╔══██╗██╔══██╗██╔══██╗  ║
║  ███████║██████╔╝██████╔╝  ║
║  ██╔══██║██╔═══╝ ██╔═══╝   ║
║  ██║  ██║██║     ██║       ║
║  ╚═╝  ╚═╝╚═╝     ╚═╝       ║
║                            ║
╚════════════════════════════╝
*/

void App::renderControlPanelGui()
{
    vir::ImGuiRenderer::newFrame();
    
    ImGui::SetNextWindowSize(ImVec2(768, 768), ImGuiCond_FirstUseEver);
    static ImGuiWindowFlags flags
    (
        ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoCollapse
    );
    ImGui::Begin(controlPanelTitle_.c_str(), NULL, flags);

    // Refresh icon if needed
    static bool isIconSet(false);
    static bool isWindowDocked(ImGui::IsWindowDocked());
    if (!isIconSet || isWindowDocked != ImGui::IsWindowDocked())
    {
        isIconSet = vir::ImGuiRenderer::setWindowIcon
        (
            controlPanelTitle_.c_str(), 
            ByteData::Icon::sTIconData, 
            ByteData::Icon::sTIconSize,
            false
        );
        isWindowDocked = ImGui::IsWindowDocked();
    }
    
    renderMenuBarGui();
    renderLayersTabBarGui();

    // Rendered last, so that the GUI is blocked starting from the same frame
    // in which a file dialog is opened. Rendered from within the control panel
    // so that it is part of the control panel's own platform window (see
    // renderFileDialogPopupGui)
    renderFileDialogPopupGui();

    ImGui::End();

    vir::ImGuiRenderer::render();
}

//----------------------------------------------------------------------------//

void App::renderFileDialogPopupGui()
{
    // File dialogs are non-blocking, so, while one is open, this modal popup
    // blocks any interaction with the GUI instead (rendering continues
    // normally). This way, nothing that the deferred action of the dialog
    // depends on (e.g., the resource being reloaded from file) can be changed
    // or deleted until the dialog is closed and the action is executed. Note
    // that opening this popup closes any other open popups and menus. Once a
    // selection is made, the popup is kept open, with a different message,
    // until the actions on the selection have been executed (see
    // FileDialog::isDone and FileDialog::isProcessingSelection)
    static const char* popupName = "File dialog##fileDialogPopup";
    const bool isFileDialogOpen = FileDialog::instance().isOpen();
    const bool isProcessingSelection = 
        FileDialog::instance().isProcessingSelection();
    const bool isPopupRequired = isFileDialogOpen || isProcessingSelection;
    if (isPopupRequired && !ImGui::IsPopupOpen(popupName))
        ImGui::OpenPopup(popupName);
    // Centered on, and forced into the viewport (i.e., the platform window) of,
    // the current window (the control panel). Otherwise, the popup might be
    // given a platform window of its own (e.g., if the control panel is not
    // docked within the main window), which stays on top of the file dialog
    ImGui::SetNextWindowPos
    (
        ImVec2
        (
            ImGui::GetWindowPos().x + .5f*ImGui::GetWindowWidth(),
            ImGui::GetWindowPos().y + .5f*ImGui::GetWindowHeight()
        ),
        ImGuiCond_Always,
        ImVec2(.5f, .5f)
    );
    ImGui::SetNextWindowViewport(ImGui::GetWindowViewport()->ID);
    if
    (
        ImGui::BeginPopupModal
        (
            popupName,
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings
        )
    )
    {
        Helpers::dimPopupParentWindow();
        if (isProcessingSelection)
            ImGui::Text
            (
                FileDialog::instance().isSaveFileDialog() ? 
                "Saving..." : 
                "Loading..."
            );
        else
        {
            ImGui::Text("Waiting for selection...");
            ImGui::TextDisabled
            (
                "If not visible, the file dialog\nmight be behind this window"
            );
        }
        if (!isPopupRequired)
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

//----------------------------------------------------------------------------//

void App::renderMenuBarGui()
{
    bool windowIconified = vir::Window::instance()->iconified();
    // Project-level actions would interfere with an ongoing export (e.g., by
    // resetting the export state, or by saving the temporary export state of
    // the project)
    bool canRunProjectActions = !exportState.isActive;
    bool canCreateOrLoad = canRunProjectActions && !windowIconified;
    bool newProjectConfirmation = false;
    bool shadersRequireRecompilation = false;
    if (ImGui::BeginMenuBar())
    {
        if (ImGui::BeginMenu("Project"))
        {
            if (ImGui::MenuItem("New", "Ctrl+N", nullptr, canCreateOrLoad))
                newProjectConfirmation = true;
            if (ImGui::MenuItem("Load", "Ctrl+O", nullptr, canCreateOrLoad))
                onLoadCallback();
            if
            (
                ImGui::MenuItem
                (
                    "Save",
                    "Ctrl+S",
                    nullptr,
                    canRunProjectActions
                )
            )
                onSaveCallback();
            if
            (
                ImGui::MenuItem
                (
                    "Save as",
                    "Ctrl+Shift+S",
                    nullptr,
                    canRunProjectActions
                )
            )
                onSaveAsCallback();
            ImGui::Separator();
            if (ImGui::BeginMenu("Export"))
            {
                renderExportMenuGui();
                ImGui::EndMenu();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Properties"))
        {   
            renderWindowPropertiesMenuGui();
            for (auto& layer : layers)
                layer->renderMenuGui();
            ImGui::Separator();
            renderShaderLanguangeExtensionsMenuGui();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Resources"))
        {
            renderResourcesMenuGui();
            shadersRequireRecompilation = 
                sharedStorage->renderMenuItemGui();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Find"))
        {
            TextEditor::renderFindReplaceToolMenuGui();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Preferences"))
        {
            renderFontPreferencesMenuGui();
            renderAutoSavePreferencesMenuGui();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help"))
        {
            CodeRepository::renderMenuItemGui();
            renderExamplesMenuGui();
            renderAboutShaderThingMenuGui();
            renderSystemInfoMenuGui();
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    if (Resource::gui.isDetachedFromControlPanel)
        renderResourcesTableGui();
    if (sharedStorage->isGuiDetachedFromMenu())
        shadersRequireRecompilation = 
            sharedStorage->renderGui();
    if (CodeRepository::isDetachedFromMenu)
        CodeRepository::renderGui();
    
    // Shortcuts are disabled while a file dialog is open (or its selection is
    // being processed), just like the rest of the GUI (see
    // renderFileDialogPopupGui)
    if (!FileDialog::instance().isBusy())
    {
        if (Helpers::isCtrlKeyPressed(ImGuiKey_R)) // Ctrl+R
            restartRendering();
        else if (Helpers::isCtrlKeyPressed(ImGuiKey_N) && canCreateOrLoad)
            newProjectConfirmation = true;
        else if (Helpers::isCtrlKeyPressed(ImGuiKey_O) && canCreateOrLoad)
            onLoadCallback();
        else if
        (
            Helpers::isCtrlShiftKeyPressed(ImGuiKey_S) &&
            canRunProjectActions
        )
            onSaveAsCallback();
        else if
        (
            Helpers::isCtrlKeyPressed(ImGuiKey_S) &&
            canRunProjectActions
        )
            onSaveCallback();
    }

    if (shadersRequireRecompilation)
        deferredActionBuffer.add
        (
            [this](){for (auto& layer : layers){layer->compileShader();}}
        );

    if (newProjectConfirmation)
        ImGui::OpenPopup("New project confirmation");
    if 
    (
        ImGui::BeginPopupModal
        (
            "New project confirmation", 
            nullptr, 
            ImGuiWindowFlags_NoResize
        )
    )
    {
        Helpers::dimPopupParentWindow();
        ImGui::Text("Are you sure you want to start a new project?");
        ImGui::Text("Any unsaved edits to the current project will be lost!");
        if (ImGui::Button("Confirm"))
        {
            deferredActionBuffer.add([this](){initialize();});
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

//----------------------------------------------------------------------------//

void App::renderLayersTabBarGui()
{
    layersHaveUncompiledEdits = false;
    layersHaveCompilationErrors = false;
    for (auto& layer : layers)
    {
        layersHaveUncompiledEdits = 
            layersHaveUncompiledEdits ||
            layer->hasUncompiledEdits;
        layersHaveCompilationErrors = 
            layersHaveCompilationErrors ||
            layer->hasCompilationErrors();
    }
    if 
    (
        layersHaveUncompiledEdits || 
        layersHaveCompilationErrors
    ) // Render compilation button 
    {
        float time = vir::Window::instance()->time()->outerTime();
        ImVec4 compileButtonColor = 
        {
            .5f*glm::sin(6.283f*(time/3+0.f/3))+.3f,
            .5f*glm::sin(6.283f*(time/3+1.f/3))+.3f,
            .5f*glm::sin(6.283f*(time/3+2.f/3))+.3f,
            1.f
        };
        ImGui::PushStyleColor(ImGuiCol_Button, compileButtonColor);
        if 
        (
            ImGui::ArrowButton("##right",ImGuiDir_Right) ||
            Helpers::isCtrlKeyPressed(ImGuiKey_B)
        )
        {
            ImGui::SetTooltip("Compiling project shaders...");
            for (auto& layer : layers)
            {
                layer->compileShader();
            }
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
        ImGui::Text("Compile all shaders");
        ImGui::SameLine();
        static ImVec4 grayColor = 
                ImGui::GetStyle().Colors[ImGuiCol_TextDisabled];
        ImGui::PushStyleColor(ImGuiCol_Text, grayColor);
        ImGui::Text("Ctrl+B");
        ImGui::PopStyleColor();
    }

    // Render list of compilation errors with formatting -----------------------
    bool errorColorPushed = false;
    if (layersHaveCompilationErrors)
    {
        ImGui::Separator();
        ImGui::PushStyleColor(ImGuiCol_Text, {1,0,0,1});
        errorColorPushed = true;
        ImGui::Text("Compilation errors in:");
    }
    Layer::renderSharedCompilationErrorsGui();
    for (auto& layer : layers) 
    {
        layer->renderCompilationErrorsGui();
    }
    if (layersHaveCompilationErrors)
        ImGui::Separator();
    if (errorColorPushed)
        ImGui::PopStyleColor();

    // Actual layers tab bar ---------------------------------------------------
    static bool reorderable = true;
    if 
    (
        ImGui::BeginTabBar
        (
            "##layersTabBar", 
            reorderable ? 
            ImGuiTabBarFlags_AutoSelectNewTabs | ImGuiTabBarFlags_Reorderable :
            ImGuiTabBarFlags_AutoSelectNewTabs
        )
    )
    {
        reorderable = true;
        if (ImGui::TabItemButton("+", ImGuiTabItemFlags_Trailing))
            createNewLayer();
        auto tabBar = ImGui::GetCurrentTabBar();
        std::pair<unsigned int, unsigned int> swap {0,0};
        for (int i = 0; i < (int)layers.size(); i++)
        {
            bool open = true;
            auto& layer = layers[i];
            std::string tabLabel = layer->name()+"###"+layer->imGuiTabId;
            if
            (
                ImGui::BeginTabItem
                (
                    tabLabel.c_str(), 
                    &open, 
                    layers.size() == 1 ? ImGuiTabItemFlags_NoCloseButton : 0
                )
            )
            {
                layer->renderTabGui();
                ImGui::EndTabItem();
            }
            if (!open) // I.e., if 'x' is pressed to delete the tab
            {
                ImGui::OpenPopup("Layer deletion confirmation");
                layer->isDeletionConfirmationPending = true;
                // For some reason, when the 'x' is pressed, the tab in question
                // is moved 
                reorderable = false;
            }
            if 
            (
                layer->isDeletionConfirmationPending && 
                ImGui::BeginPopupModal
                (
                    "Layer deletion confirmation",
                    0,
                    ImGuiWindowFlags_NoResize
                )
            )
            {
                Helpers::dimPopupParentWindow();
                ImGui::Text
                (
                    "Are you sure you want to delete '%s'?", 
                    layer->name().c_str()
                );
                ImGui::Text("This action cannot be undone!");
                if (ImGui::Button("Delete"))
                {
                    // Captured by pointer, as the layers might be re-ordered
                    // before the action is executed
                    auto layerPtr = layer.get();
                    deferredActionBuffer.add
                    (
                        [layerPtr, this]()
                        {
                            auto it = std::find
                            (
                                layers.begin(),
                                layers.end(),
                                layerPtr
                            );
                            if (it == layers.end())
                                return;
                            // If the layer renders to a framebuffer, its
                            // resource refers to the layer's own framebuffer
                            // and name, so it must be removed first
                            removeLayerFromResources(it->getWeak());
                            layers.erase(it);
                        }
                    );
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel"))
                {
                    layer->isDeletionConfirmationPending = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
                continue;
            }
            auto tab = ImGui::TabBarFindTabByID
            (
                tabBar, 
                ImGui::GetID(tabLabel.c_str())
            );
            int order = std::min
            (
                ImGui::TabBarGetTabOrder(tabBar, tab),
                (int)layers.size()-1
            );
            if (order != i)
                swap = {order, i};
        }
        if (swap.first != swap.second)
        {
            const auto d1 = layers[swap.first]->depth();
            const auto d2 = layers[swap.second]->depth();
            std::swap
            (
                layers[swap.first], 
                layers[swap.second]
            );
            layers[swap.first]->setDepth(d1);
            layers[swap.second]->setDepth(d2);
            swap = {0, 0};
        }
        ImGui::EndTabBar();
    }
}

}
