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

#include <string>

#include "vir/include/vmacros.h"
#include "thirdparty/imgui/imgui.h"

#include "shaderthing/include/deferredactionbuffer.h"
#include "shaderthing/include/typedefs.h"

namespace ShaderThing
{

//----------------------------------------------------------------------------//

struct Font
{
    ImFont*      imFont                    = nullptr;
    float*       scale                     = nullptr;
    ImFontConfig imFontConfig              = {}; 
    bool         isJapaneseLoaded          = false;
    bool         isSimplifiedChineseLoaded = false;
    bool         isLegacyRenderingEnabled  = true;
};

//----------------------------------------------------------------------------//

struct Project
{
    std::string        filepath          = "";
    std::string        filename          = "untitled.stf";
    const std::string* exampleToBeLoaded = nullptr;
    bool               forceSaveAs       = true;
    bool               isAutoSaveEnabled = true;
    float              timeSinceLastSave = 0.f;
    float              autoSaveInterval  = 60.f;
};

//----------------------------------------------------------------------------//

struct RenderState
{
    bool              isPaused                = false;
    bool              isTiledRenderingEnabled = false;
    bool              isVSyncEnabled          = true;
    unsigned int      frameIndex              = 0;
    unsigned int      passIndex               = 0;
    unsigned int      tileIndex               = 0;
    unsigned int      nTiles                  = 1;
    unsigned int      nTilesCache;
    // Requested via the GUI, but not applied until the frame being rendered
    // is complete, 0 if none
    unsigned int      nTilesRequested         = 0;
    float             lowerFpsLimit           = 5.0;
    struct Toggles
    {
        bool stepToNextFrame                  = false;
    };
    Toggles           toggles                 = {};
};

//----------------------------------------------------------------------------//

struct RenderResult
{
    bool renderPassesComplete;
    bool flipWindowBuffer;
};

//----------------------------------------------------------------------------//

enum class ExportType
{
    Image,
    GIF,
    VideoFrames
};

struct ExportState
{
    ExportType             type      = ExportType::Image;
    
    UPtr<vir::Framebuffer> framebuffer;
    unsigned char*         framebufferData = nullptr;
    UPtr<vir::GifEncoder>  gifEncoder;

    bool         isActive                        = false;
    bool         isAveragedPaletteReady          = false;
    bool         areRenderPassesOnFirstFrameOnly = false;
    bool         resetFrameCounterAfterExport    = true;
    unsigned int frameIndex                      = 0;
    unsigned int nFrames                         = 0;
    unsigned int nRenderPasses                   = 1;
    float        startTime                       = 0.f;
    float        endTime                         = 1.f;
    float        timeStep                        = 0.f;
    float        fps                             = 60.f;
    float        outputResolutionScale           = 1.0;
    std::string  outputFilepath;
    glm::vec2    outputResolution                = {0, 0};
    PaletteMode  gifPaletteMode                  = PaletteMode::Dynamic;
    unsigned int gifPaletteBitDepth              = 8;
    unsigned int gifAlphaCutoff                  = 0;
    DitherMode   gifDitherMode                   = DitherMode::None;
    
    struct Cache
    {
        std::string outputFilepathExtended;
        bool        outputResolutionChanged      = false;
        float       originalTime;
        glm::vec2   originalResolution;
    };
    struct Toggles
    {
        bool        outputResolutionChanged         = false;
    };
    Cache        cache                           = {};
    Toggles      toggles                         = {};

    unsigned int nRenderPassesOfCurrentFrame() const
    {
        return 
            areRenderPassesOnFirstFrameOnly && frameIndex > 0 ? 
            1u : 
            nRenderPasses;
    }
    unsigned int nRenderPassesTotal() const
    {
        return 
            areRenderPassesOnFirstFrameOnly ? 
            nRenderPasses + std::max(nFrames, 1u) - 1u :
            nRenderPasses*std::max(nFrames, 1u);
    }
};

//----------------------------------------------------------------------------//

// Forwards
class Layer;
class Resource;
class SharedStorage;
class SharedUniforms;
class Uniform;

class App
{
private:
    std::string          controlPanelTitle_           = "Control panel###CP";
    Font                 font_;
    Project              project_;
public:
    DeferredActionBuffer deferredActionBuffer;
    RenderState          renderState;
    ExportState          exportState;
    UPtr<SharedStorage>  sharedStorage;
    UPtr<SharedUniforms> sharedUniforms;
    UPtrVector<Layer>    layers;
    bool                 layersHaveUncompiledEdits   = false;
    bool                 layersHaveCompilationErrors = false;
    UPtrVector<Resource> resources;
public:

    App();

    // Logic -------------------------------------------------------------------

    void initialize();

    // Applies the 'Legacy rendering' font preference at the current UI scale.
    // To be called between frames
    void updateLegacyRendering();

    void createNewLayer(bool compileShader=true);

    // Recompiles all layer shaders if any resource requested it, e.g., after
    // a change of its internal format. To be called before rendering
    void compileShadersIfRequestedByResources();

    RenderResult renderShaders();
    
    void update();

    void beginExport();

    void exportFrame();

    void endExport();
    
    void setWindowResolution
    (
        glm::ivec2 resolution, 
        const bool windowFrameManuallyDragged,
        const bool prepareForExport = false
    );

    void setRenderingTiles(int nTiles);

    void addLayerToResources(WPtr<Layer> layer);

    void removeLayerFromResources(WPtr<Layer> layer);

    bool isLayerOrResourceNameInUse
    (
        const std::string& name,
        const Layer* skipLayer,
        const Resource* skipResource = nullptr
    ) const;

    bool isUniformNameInUse
    (
        const std::string& name,
        const Uniform* uniform,
        bool isShared
    ) const;

    void assignResourceToUniform
    (
        const UPtr<Resource>& resource, 
        UPtr<Uniform>& uniform
    );

    void restartRendering();

    void toggleRenderingPaused(bool dueToFlowFps);

    void toggleKeyboardInputs();

    void toggleMouseInputs();

    void toggleCameraMouseInputs();

    void toggleCameraKeyboardInputs();

    void setMouseInputsClamped(bool flag);

    void setMouseCaptured(bool flag);

    // Returns false if the project could not be written to disk
    bool saveTo
    (
        const std::string& filepath, 
        bool triggeredByAutosave = false
    );

    // Returns false if the project file or data cannot be read
    bool loadFrom
    (
        const std::string& filepathOrData,
        bool fromMemory
    );

    void updateLayersDueToUniformTypeOrNameChanged
    (
        UPtr<Uniform>& uniform, 
        bool recompileShaders = false
    );

    void updateLayersDueToUniformDeletion
    (
        UPtr<Uniform>& uniform
    );

    // Project-related ---------------------------------------------------------

    void onLoadCallback();

    void onSaveAsCallback();

    void onSaveCallback();

    // GUI ---------------------------------------------------------------------

    // General

    void renderControlPanelGui();

    void renderMenuBarGui();

    void renderFileDialogPopupGui();

    // Menu bar entries

    void renderExportMenuGui();

    void renderWindowPropertiesMenuGui();

    void renderShaderLanguangeExtensionsMenuGui();

    void renderFontPreferencesMenuGui();

    void renderAutoSavePreferencesMenuGui();

    void renderExamplesMenuGui();

    void renderAboutShaderThingMenuGui();

    void renderSystemInfoMenuGui();

    // Main view

    void renderLayersTabBarGui();

    // Uniforms

    void renderUniformsTabGui(Layer* layer);

    // Returns table row count
    int renderBuiltInUniformsGui();

    // Returns status of rendered uniform row (true = modified)
    bool renderUniformsTableRowGui
    (
        int row,
        UPtr<Uniform>& uniform,
        Layer* layer
    );

    // Resources

    void renderResourcesMenuGui();

    void renderResourcesTableGui();

    void renderResourcesTableRowGui(int row);

    void renderAddResourceButtonGui(int row);

    template<typename ResourceType>
    void renderLoadResourceFromFileMenuItemGui
    (
        const std::string& text,
        const std::string& dialogTitle,
        const std::vector<std::string>& dialogFilters
    );

    // EditorGuiDataType is any of the editor data types of ResourceType for
    // which ResourceType provides create and renderEditorButtonGui overloads
    // (e.g., CubemapResource::EditorGuiData or BlankEditorGuiData)
    template<typename ResourceType, typename EditorGuiDataType>
    void renderCreateResourcePopup
    (
        const std::string& label,
        const std::string& popupId,
        EditorGuiDataType& egd
    );
};

//----------------------------------------------------------------------------//

}