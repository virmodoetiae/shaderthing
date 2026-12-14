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

#include "thirdparty/imgui/imgui_internal.h"
#include "thirdparty/stb/stb_image_write.h"

#include "vir/include/vir.h"

#include "shaderthing/include/app.h"
#include "shaderthing/include/bytedata.h"
#include "shaderthing/include/eventmanager.h"
#include "shaderthing/include/filedialog.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/resource.h"
#include "shaderthing/include/sharedstorage.h"
#include "shaderthing/include/shareduniforms.h"
#include "shaderthing/include/statusbar.h"
#include "shaderthing/include/uniform.h"

namespace ShaderThing
{

//----------------------------------------------------------------------------//

App::App()
{
    initialize();

    auto window = vir::Window::instance();
    
    while(window->isOpen())
    {   
        // Render GUI and record actions that should only be applied after
        // GUI rendering (deferred actions, e.g., deleting layers, uniforms, 
        // etc.)
        renderControlPanelGui();
        deferredActionBuffer.process();
        compileShadersIfRequestedByResources();
        auto renderResult = renderShaders();
        update();
        if (exportState.isActive && renderResult.renderPassesComplete)
            exportFrame();
        window->update(renderResult.flipWindowBuffer);
    }
}

//----------------------------------------------------------------------------//

void App::initialize()
{
    static bool firstTime = true;

    // General appState reset
    project_ = {};
    renderState = {};
    Layer::resetSharedSourceEditor();
    exportState = {};
    sharedStorage.reset();
    sharedStorage = SharedStorage::create();
    sharedUniforms.reset();
    sharedUniforms = vir::makeUnique<SharedUniforms>();
    resources.clear();
    layers.clear();

    // Reset event manager
    if (GPtr<EventManager>::valid())
    {
        GPtr<EventManager>::reset();
    }

    // Window setup
    auto window = vir::Window::instance();
    window->setSize(512, 512);
    window->setVSync(renderState.isVSyncEnabled);
    if (firstTime)
    {
        // Set window icon
        window->setIcon
        (
            (unsigned char*)ByteData::Icon::sTIconData,
            ByteData::Icon::sTIconSize,
            false
        );
    }
    std::string windowTitle = "ShaderThing - " + project_.filename;
    window->setTitle(windowTitle);

    // ImGui setup
    ImGuiIO& io = ImGui::GetIO();
    // Do not save config to .ini file
    if (firstTime)
    {
        io.IniFilename = NULL;
        io.ConfigDockingTransparentPayload = true;
    }
    // Colors of ImGui's Dark style (as set by vir) prior to its refresh in
    // ImGui 1.93, which lowered its contrast (e.g., the comments of the text
    // editor, whose background is partially transparent, were hard to read)
    auto& colors = ImGui::GetStyle().Colors;
    colors[ImGuiCol_TextDisabled]       = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    ImVec4& windowBg = colors[ImGuiCol_WindowBg];
    windowBg = ImVec4(0.06f, 0.06f, 0.06f, windowBg.w); // Alpha as set by vir
    colors[ImGuiCol_ChildBg]            = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_PopupBg]            = ImVec4(0.08f, 0.08f, 0.08f, 0.94f);
    colors[ImGuiCol_FrameBg]            = ImVec4(0.16f, 0.29f, 0.48f, 0.54f);
    colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.26f, 0.59f, 0.98f, 0.40f);
    colors[ImGuiCol_FrameBgActive]      = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
    colors[ImGuiCol_TableHeaderBg]      = ImVec4(0.19f, 0.19f, 0.20f, 1.00f);
    colors[ImGuiCol_TableBorderStrong]  = ImVec4(0.31f, 0.31f, 0.35f, 1.00f);
    colors[ImGuiCol_TableBorderLight]   = ImVec4(0.23f, 0.23f, 0.25f, 1.00f);
    colors[ImGuiCol_DockingEmptyBg]     = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    // Added in ImGui 1.93: checked checkboxes previously used FrameBg
    colors[ImGuiCol_CheckboxSelectedBg] = colors[ImGuiCol_FrameBg];
    // Custom tab bar color styling
    auto scaleColor = [](unsigned int cid, float s)
    {
        auto& style = ImGui::GetStyle();
        ImVec4& c = style.Colors[cid];
        c.x*=s;
        c.y*=s;
        c.z*=s;
        c.w*=s;
    };
    // Once only, as the scaling would otherwise accumulate every time a new
    // project is started
    if (firstTime)
    {
        scaleColor(ImGuiCol_Tab, .8);
        scaleColor(ImGuiCol_TabSelected, 1.05);
        scaleColor(ImGuiCol_TabHovered, 1.05);
    }
    // ImGui's own modal dimming is disabled, as it is applied to all viewports,
    // including the main window, where it would accumulate when tiled
    // rendering is enabled. Modals dim their parent windows only instead, via
    // Helpers::dimPopupParentWindow
    ImGui::GetStyle().Colors[ImGuiCol_ModalWindowDimBg].w = 0.f;
    
    // Font setup
    auto& font = font_;
    float baseFontSize = 26.f;
    // The 26-36.5 ratio between Western writing systems' characters and
    // Asian logograms/characters is set so that the latter are (almost)
    // exactly twice as wide as the former, for readability, valid for the
    // selected fonts at hand
    if (firstTime)
    {
        // Set once only, as the fonts merged later on (Japanese, Chinese) use
        // this same config, as left by the merged copy of the main font below
        font.imFontConfig.PixelSnapH = true;
        font.imFontConfig.OversampleV = 3.0;
        font.imFontConfig.OversampleH = 3.0;
        font.imFontConfig.RasterizerMultiply = 1.0;
        // Glyph ranges are ignored by renderer backends with dynamic font
        // atlases (e.g., OpenGL3) since ImGui 1.92, as they load any glyph of a
        // font on demand. Hence, the Cyrillic and Greek characters and the
        // additional symbols (less/greater than or equal to), which are
        // rasterized with a larger RasterizerMultiply, are excluded from the
        // main font, so as to be provided by its merged copy instead
        static const ImWchar mergedCopyRanges[] =
        {
            0x0370, 0x03FF, // Greek and Coptic
            0x0400, 0x052F, // Cyrillic, Cyrillic Supplement
            0x2264, 0x2265, // Less/greater than or equal to
            0x2DE0, 0x2DFF, // Cyrillic Extended-A
            0xA640, 0xA69F, // Cyrillic Extended-B
            0
        };
        font.imFontConfig.GlyphExcludeRanges = mergedCopyRanges;
        font.imFont = io.Fonts->AddFontFromMemoryCompressedTTF
        (
            (void*)ByteData::Font::CousineRegularData,
            ByteData::Font::CousineRegularSize, 
            baseFontSize,
            &font.imFontConfig
        );
        font.imFontConfig.GlyphExcludeRanges = nullptr;
        font.imFontConfig.MergeMode = true;
        font.imFontConfig.RasterizerMultiply = 1.25;
        io.Fonts->AddFontFromMemoryCompressedTTF
        (
            (void*)ByteData::Font::CousineRegularData, 
            ByteData::Font::CousineRegularSize,
            baseFontSize,
            &font.imFontConfig
        );

        // Font icons from FontAwesome5 (free)
        float iconFontSize = baseFontSize*2.f/3.f;
        ImFontConfig iconConfig; 
        iconConfig.MergeMode = true; 
        iconConfig.PixelSnapH = true; 
        iconConfig.GlyphMinAdvanceX = iconFontSize;
        io.Fonts->AddFontFromMemoryCompressedTTF
        ( 
            (void*)ByteData::Font::FontAwesome5FreeSolid900Data, 
            ByteData::Font::FontAwesome5FreeSolid900Size, 
            iconFontSize,
            &iconConfig
        );
    }
    // UI scale (ImFont::Scale is obsolete since ImGui 1.92)
    ImGui::GetStyle().FontScaleMain = 0.6f;
    font.scale = &ImGui::GetStyle().FontScaleMain;
    font.isLegacyRenderingEnabled = true;

    //
    exportState.gifEncoder = vir::makeUnique<vir::GifEncoder>();
    exportState.outputResolution = sharedUniforms->iResolution;

    // Initialize shared uniforms
    sharedUniforms->initialize(renderState, exportState);

    // Create default layer
    createNewLayer();

    // Initialize event manager
    GPtr<EventManager>(new EventManager(*this));

    if (firstTime)
        firstTime = false;
};

//----------------------------------------------------------------------------//

void App::updateLegacyRendering()
{
    // Since ImGui 1.93, shapes (e.g., text selections and cursors) are drawn
    // anti-aliased if their coordinates are not integers, and lines, circles,
    // etc. are positioned slightly differently. ImGui provides a global option
    // to draw them as before
    bool isLegacy = font_.isLegacyRenderingEnabled;
    ImGui::GetIO().ConfigDebugDrawListDefaultsToStrokeLegacy = isLegacy;

    // Since ImGui 1.92, text is rasterized at the size it is displayed at,
    // whereas it used to be rasterized at the base font size and scaled down
    // to the UI scale when drawn, as in ShaderThing 1.x, which looks softer.
    // The latter is emulated by rasterizing at a density that offsets the UI
    // scale
    ImFont* imFont = font_.imFont;
    float baseSize = imFont->LegacySize;
    float size = ImMax(IM_ROUND(baseSize*(*font_.scale)), 1.f);
    float density = isLegacy ? baseSize/size : 1.f;
    bool isDensityChanged = false;
    for (ImFontConfig* source : imFont->Sources)
    {
        if (source->RasterizerDensity == density)
            continue;
        source->RasterizerDensity = density;
        isDensityChanged = true;
    }
    // Discard all glyphs rasterized at the previous density
    if (isDensityChanged)
        ImFontAtlasFontDiscardBakes(ImGui::GetIO().Fonts, imFont, 0);
}

//----------------------------------------------------------------------------//

void App::setWindowResolution
(
    glm::ivec2 resolution, 
    const bool windowFrameManuallyDragged,
    const bool prepareForExport
)
{
    // Limit resolution if not about to export
    static const auto window = vir::Window::instance();
    if (!prepareForExport)
    {
        auto monitorScale = window->contentScale();
        glm::ivec2 minResolution = {120*monitorScale.x, 1};
        glm::ivec2 maxResolution = window->primaryMonitorResolution();
        resolution.x = 
            std::max(std::min(resolution.x, maxResolution.x), minResolution.x);
        resolution.y = 
            std::max(std::min(resolution.y, maxResolution.y), minResolution.y);
    }

    auto& su = *(sharedUniforms);

    // Store in iResolution & update aspectRatio
    su.iResolution = resolution;
    su.iAspectRatio = ((float)resolution.x)/resolution.y;

    // If not preparing for export, reset export resolution and its scale if
    // the window is resized in any way (either manullay or via the GUI). Not
    // necessary but I like this behavior better
    if (!prepareForExport)
    {
        exportState.outputResolution = resolution;
        exportState.outputResolutionScale = 1.f;
    }

    // Update screen camera
    su.screenCamera->setViewportHeight
    (
        std::min(1.0f, 1.0f/su.iAspectRatio)
    );
    su.screenCamera->update();

    //iMVP_ = screenCamera_->projectionViewMatrix();
    su.vertex.uniformBuffer->markUniformForSubmission(su.iMVPUniform.get());
    su.fragment.uniformBuffer->markUniformForSubmission(su.iAspectRatioUniform.get());
    su.fragment.uniformBuffer->markUniformForSubmission(su.iResolutionUniform.get());
    
    // Set the actual window resolution and propagate event if not preparing
    // for export
    if (!prepareForExport && !windowFrameManuallyDragged)
        window->setSize
        (
            resolution.x,
            resolution.y
        );
}

//----------------------------------------------------------------------------//

void App::update()
{
    auto& su = *(sharedUniforms);
    
    bool advanceFrame;
    float timeStep;
    if (exportState.isActive)
    {
        // renderShaders, which runs before this, has already moved passIndex
        // on to the next pass, i.e., back to 0 if the pass just rendered was
        // the last one of the frame being exported
        if (renderState.passIndex == 0)
        {
            advanceFrame = true;
            timeStep = exportState.timeStep;
        }
        else
        {
            advanceFrame = false;
            timeStep = 0;
        }
    }
    else
    {
        timeStep = (su.isTimeDeltaSmooth ?
            vir::Window::instance()->time()->smoothOuterTimestep() : 
            vir::Window::instance()->time()->outerTimestep());
        if (renderState.isTiledRenderingEnabled)
        {
            static float cumulatedTimeStep = 0;
            if (!renderState.isPaused)
                cumulatedTimeStep += timeStep;
            if (renderState.tileIndex == 0)
            {
                timeStep = cumulatedTimeStep;
                cumulatedTimeStep = 0;
                advanceFrame = true;
            }
            else
            {
                timeStep = 0;
                advanceFrame = false;
            }
        }
        else
            advanceFrame = true;
    }

    if (!su.isTimePaused)
    {
        su.iTime += timeStep;
        if (advanceFrame)
            su.iTimeDelta = timeStep;
    }
    else if 
    (
        advanceFrame && 
        (
            renderState.toggles.stepToNextFrame || 
            su.toggles.stepToNextTimeStep
        )
    )
        su.iTime += su.iTimeDelta;

    const glm::vec2& timeLoopBounds(su.iTimeUniform->gui.bounds);
    if (su.isTimeLooped && su.iTime >= timeLoopBounds.y)
    {
        auto duration = timeLoopBounds.y-timeLoopBounds.x;
        auto fraction = 
            (su.iTime-timeLoopBounds.y)/std::max(duration, 1e-6f);
        fraction -= (int)fraction;
        su.iTime = timeLoopBounds.x + duration*fraction;
    }
    
    if 
    (
        advanceFrame && 
        !(
            renderState.isPaused && 
            !renderState.toggles.stepToNextFrame
        )
    )
        ++renderState.frameIndex;

    // The shaderCamera has its own event listeners, but all of its updates are
    // deferred (just like here, nothing is processed/sent to the GPU in the
    // event callback), so we update it here and check whether the GPU data
    // should be updated as well
    su.shaderCamera->update();

    // Re-gen random number
    if (!su.isRandomNumberGeneratorPaused)
        su.iRandom = std::uniform_real_distribution<float>(0, 1)
        (
            su.rndGenerator
        );

    if 
    (
        su.iWASD != su.shaderCamera->position() ||
        su.iLook != su.shaderCamera->z()
    )
    {
        su.iWASD = su.shaderCamera->position();
        su.iLook = su.shaderCamera->z();
        su.iUserAction = true;
        su.toggles.updateDataRangeII = true;
    }
    
    // This would be the legacy 'dataRangeI' as it is always marked for sub. 
    // The 'dataRangeII' is updated on request via the toggles, and marked
    // right before uniform submission. 'dataRangeIII' is used for mouse/camera/
    // keyboard inputs and is marked for sub in the EventManager
    su.fragment.uniformBuffer->markContiguousUniformsForSubmission
    (
        su.iFrameUniform.get(), 
        su.iRandomUniform.get()
    );

    for (auto& resource : resources)
        resource->update({sharedUniforms->iTime, timeStep});
    
    // Auto-save if applicable 
    if 
    (
        project_.isAutoSaveEnabled && 
        project_.filepath.size() > 0 && 
        !exportState.isActive
    )
    {
        if (project_.timeSinceLastSave > project_.autoSaveInterval)
            deferredActionBuffer.add
            (
                [this](){saveTo(project_.filepath+".bak", true);}
            );
        else
            project_.timeSinceLastSave += 
                vir::Window::instance()->time()->outerTimestep();
    }

    // Compute fps and set in window title, also, check if renderState should stop
    // if fps too low for too long
    static int elapsedFrames(0);
    static float elapsedTime(0);
    static int fpsUpdateCounter(0);
    static bool shouldStopRendering(true);
    float fpsUpdatePeriod = 0.5f;
    float maxLowFpsPeriod = 2.0f;

    elapsedFrames++;
    elapsedTime += vir::Window::instance()->time()->outerTimestep();
    
    if (elapsedTime >= fpsUpdatePeriod)
    {
        double fps = elapsedFrames/elapsedTime;
        if (renderState.isTiledRenderingEnabled)
        {
            double wFps = fps/renderState.nTiles;
            controlPanelTitle_ = 
                "Control panel - "+project_.filename+" (window: "+
                Helpers::format(wFps,1)+" fps | GUI: "+
                Helpers::format(fps,1)+" fps)"+"###CP";
        }
        else
            controlPanelTitle_ = 
                "Control panel - "+project_.filename+" ("+
                Helpers::format(fps,1)+" fps)"+"###CP";
        elapsedFrames = 0;
        elapsedTime = 0;
        if (!exportState.isActive)
        {
            fpsUpdateCounter++;
            shouldStopRendering = 
                shouldStopRendering && fps < renderState.lowerFpsLimit;
            if (fpsUpdateCounter >= int(maxLowFpsPeriod/fpsUpdatePeriod))
            {
                if (shouldStopRendering && !renderState.isPaused)
                    toggleRenderingPaused(true); 
                fpsUpdateCounter = 0;
                shouldStopRendering = true;
            }
        }
    }
}

//----------------------------------------------------------------------------//

void App::beginExport()
{
    // Setup app state to begin performing an export
    auto& es = exportState;
    es.outputFilepath = FileDialog::instance().selection().front();
    FileDialog::instance().clearSelection();
    es.isActive = true;
    es.frameIndex = 0;
    if (es.type != ExportType::Image)
    {
        float Dt = es.endTime-es.startTime;
        es.nFrames = std::max(es.fps*Dt+.5f, 1.f);
        es.timeStep = Dt/es.nFrames;
    }
    else
    {
        es.nFrames = 1;
        es.timeStep = 0.f;
    }
    es.framebuffer = vir::Framebuffer::create
    (
        es.outputResolution.x, 
        es.outputResolution.y
    );
    if (es.framebufferData != nullptr)
        delete[] es.framebufferData;
    es.framebufferData = 
        new unsigned char[es.framebuffer->colorBufferDataSize()];

    // Restored by endExport as per renderState.isVSyncEnabled
    vir::Window::instance()->setVSync(false);

    // From legacy sharedUniforms.prepareForExport(...)
    bool setTime = es.type != ExportType::Image;
    if (setTime && sharedUniforms->isTimePaused)
        sharedUniforms->isTimePaused = false;
    es.cache.originalTime = sharedUniforms->iTime;
    
    renderState.frameIndex = 0;
    if (setTime)
        sharedUniforms->iTime = es.startTime;
    es.cache.originalResolution = sharedUniforms->iResolution;
    setWindowResolution(es.outputResolution, false, true);
    sharedUniforms->toggles.updateDataRangeII = true;

    // From legacy Layer::prepareForExport(...)
    if (renderState.isTiledRenderingEnabled)
        setRenderingTiles(1);
    for (auto& layer : layers)
    {
        layer->exportSettings.originalResolution = layer->resolution();
        layer->setResolution
        (
            layer->exportSettings.resolution, 
            false, 
            false, 
            false
        );
    }

    // From legacy Resource::prepareAnimationsForExport(...)
    bool forceResumeTime = es.type != ExportType::Image;
    bool cacheTime = true;
    for (auto& resource : resources)
    {
        if (resource->type() != Resource::Type::AnimatedTexture2D)
            continue;
        auto animation = (AnimatedTexture2DResource*)resource.get();
        if (!animation->isAnimationBoundToGlobalTime)
            continue;
        if (animation->isAnimationPaused && !forceResumeTime)
            continue;
        if (cacheTime)
            animation->cachedTime = animation->native()->time();
        if (forceResumeTime)
            animation->native()->setTime(es.startTime);
    }

    if (es.type == ExportType::GIF && !es.gifEncoder->isFileOpen())
        es.gifEncoder->openFile
        ( 
            es.outputFilepath.c_str(),
            es.outputResolution.x, 
            es.outputResolution.y, 
            es.gifPaletteBitDepth,
            es.gifPaletteMode,
            es.gifAlphaCutoff > 0 ?
                vir::Quantizer::Settings::IndexMode::Alpha :
                vir::Quantizer::Settings::IndexMode::Default
        );
}

//----------------------------------------------------------------------------//

void App::exportFrame()
{
    auto& es = exportState;
    if (!es.isActive)
        return;
    ++es.frameIndex;
    switch (es.type)
    {
        case (ExportType::Image) :
        case (ExportType::VideoFrames) :
        {
            const char* filepath;
            if (es.type == ExportType::VideoFrames)
            {
                // Save frame FPS and frame number in out path as well. If
                // the FPS is not an integer, the '.' is replaced by a 'd'
                // (for 'dot') so not to mess with the file extension
                auto fps = Helpers::format(es.fps, 2);
                std::replace(fps.begin(), fps.end(), '.', 'd');
                fps = "_"+fps+"_"+std::to_string(es.frameIndex);
                es.cache.outputFilepathExtended = 
                    Helpers::appendToFilename
                    (
                        es.outputFilepath, 
                        fps
                    );
                filepath = es.cache.outputFilepathExtended.c_str();
            }
            else
                filepath = es.outputFilepath.c_str();
            es.framebuffer->readColorBufferData
            (
                es.framebufferData, 
                true, 
                false
            );
            stbi_write_png
            (
                filepath, 
                es.outputResolution.x,
                es.outputResolution.y,
                4, 
                (const void*)es.framebufferData, 
                4*es.outputResolution.x // <- stride
            );
            break;
        }
        case (ExportType::GIF) :
        {
            if 
            (
                es.gifPaletteMode == PaletteMode::StaticAveraged &&
                !es.isAveragedPaletteReady
            )
                es.gifEncoder->cumulatePaletteForAveraging
                (
                    es.framebuffer.get()
                );
            else
                es.gifEncoder->encodeFrame
                (
                    es.framebuffer.get(),
                    {   // Encoding options
                        std::max(int(100.0f/es.fps), 1), // fps
                        true,                            // flip Y
                        es.gifDitherMode,                // 
                        0,                               // Dither thres.
                        (int)es.gifAlphaCutoff
                    }
                );
            break;
        }
    }
    if (es.frameIndex == es.nFrames)
        endExport();
}

//----------------------------------------------------------------------------//

void App::endExport()
{
    auto& es = exportState;
    es.frameIndex = 0;
    if 
    (
        es.gifPaletteMode == PaletteMode::StaticAveraged && 
        !es.isAveragedPaletteReady
    )
    {
        renderState.frameIndex = 0;
        sharedUniforms->iTime = es.startTime;
        for (auto& resource : resources)
        {
            if (resource->type() != Resource::Type::AnimatedTexture2D)
                continue;
            auto animation = (AnimatedTexture2DResource*)resource.get();
            if (!animation->isAnimationBoundToGlobalTime)
                continue;
            if (animation->isAnimationPaused)
                continue;
            animation->native()->setTime(es.startTime);
        }
        es.isAveragedPaletteReady = true;
    }
    else
    {
        es.isActive = false;
        delete[] es.framebufferData;
        es.framebufferData = nullptr;

        if (es.gifEncoder->isFileOpen())
            es.gifEncoder->closeFile();
        
        vir::Window::instance()->setVSync(renderState.isVSyncEnabled);
        if (es.resetFrameCounterAfterExport)
            renderState.frameIndex = 0;
        sharedUniforms->iTime = es.cache.originalTime;
        sharedUniforms->toggles.updateDataRangeII = true;

        auto or0 = es.outputResolution;
        auto ors0 = es.outputResolutionScale;
        setWindowResolution(es.cache.originalResolution, false, false);
        es.outputResolution = or0;
        es.outputResolutionScale = ors0;

        // Legacy from Layer::resetAfterExport(...)
        for (auto& layer : layers)
        {
            layer->setResolution
            (
                layer->exportSettings.originalResolution, 
                false, 
                false, 
                false
            );
        }
        if (renderState.nTiles > 1)
            setRenderingTiles(renderState.nTilesCache);

        // Legacy from Resource::resetAnimationsAfterExport(...)
        for (auto& resource : resources)
        {
            if (resource->type() != Resource::Type::AnimatedTexture2D)
                continue;
            auto animation = (AnimatedTexture2DResource*)resource.get();
            if (!animation->isAnimationBoundToGlobalTime)
                continue;
            if (animation->isAnimationPaused)
                continue;
            animation->native()->setTime(animation->cachedTime);
        }

        es.isAveragedPaletteReady = false;
    }
}

//----------------------------------------------------------------------------//

void App::restartRendering()
{
    deferredActionBuffer.add
    (
        [this]()
        {
            renderState.frameIndex = 0;
            if (sharedUniforms->isTimeResetOnFrameCounterReset)
                sharedUniforms->iTime = 0;
            for (auto& layer : layers)
            {
                layer->clearFramebuffers();
            }
        },
        [this]() -> bool
        {
            return renderState.isTiledRenderingEnabled ?
                renderState.tileIndex == 0 : 
                true;
        }
    );
}

//----------------------------------------------------------------------------//

void App::toggleRenderingPaused(bool dueToLowFps)
{
    renderState.isPaused = 
        !renderState.isPaused;
    
    if (renderState.isPaused)
    {
        sharedUniforms->isTimePausedBecauseRenderingPaused = 
            !sharedUniforms->isTimePaused;
        sharedUniforms->isTimePaused = true;
    }
    else if 
    (
        sharedUniforms->isTimePausedBecauseRenderingPaused
    )
        sharedUniforms->isTimePaused = false;

    // It would be better to update the StatusBar messages elsewhere, but
    // whatever
    if (renderState.isPaused)
    {
        StatusBar::removeMessageFromQueue("Rendering resumed");
        StatusBar::queueMessage
        (
            dueToLowFps ? 
"Rendering paused because of low FPS. Resume in Properties->Window" :
"Rendering paused"
        );
    }
    else
    {
        StatusBar::removeMessageFromQueue
        (
"Rendering paused because of low FPS. Resume in Properties->Window"
        );
        StatusBar::removeMessageFromQueue
        (
"Rendering paused"
        );
        StatusBar::queueTemporaryMessage
        (
            "Rendering resumed", 
            StatusBar::defaultMessageDuration,
            0xff25ff50
        );
    }
}

//----------------------------------------------------------------------------//

void App::createNewLayer(bool compileShader)
{
    unsigned int id = Helpers::findSmallestFreeLayerId(layers);
    auto& layer = layers.emplace_back(Layer::create(id, *this));
    if (compileShader)
        layer->compileShader();
    if (renderState.isTiledRenderingEnabled)
        setRenderingTiles(renderState.nTiles);
}

//------------------------------------------------------------------------------

void App::compileShadersIfRequestedByResources()
{
    // All requests are consumed, even if one is enough
    bool compileShaders = false;
    for (auto& resource : resources)
        compileShaders =
            resource->consumeShaderRecompilationRequest() || compileShaders;
    if (!compileShaders)
        return;
    for (auto& layer : layers)
        layer->compileShader();
}

//------------------------------------------------------------------------------

void App::setRenderingTiles(int nTiles)
{
    nTiles = std::max(nTiles, 1);

    // Applied only once all tiles of the frame being rendered, if any, have
    // been rendered, i.e., right away if between frames, as the next frame
    // would otherwise read, as the previous frame, one rendered in part only.
    // Of the deferred requests, only the latest one is applied
    if (renderState.tileIndex != 0)
    {
        renderState.nTilesRequested = nTiles;
        deferredActionBuffer.add
        (
            [this, nTiles]()
            {
                if (renderState.nTilesRequested != (unsigned int)nTiles)
                    return;
                renderState.nTilesRequested = 0;
                setRenderingTiles(nTiles);
            },
            [this]()
            {
                return renderState.tileIndex == 0;
            }
        );
        return;
    }
    renderState.nTilesRequested = 0;

    if (layers.size() == 0)
        return;
    renderState.isTiledRenderingEnabled = nTiles > 1;
    renderState.nTilesCache = renderState.nTiles;
    renderState.nTiles = nTiles;
    renderState.tileIndex = 0;
    double largestLayerSize = 0.0; // Mpx
    for (auto& layer : layers)
    {
        double layerSize = 
            ((double)layer->resolution().x/1024.0)*
            ((double)layer->resolution().y/1024.0);
        if (layerSize > largestLayerSize)
            largestLayerSize = layerSize;
    }
    for (auto& layer : layers)
    {
        double layerSize = 
            ((double)layer->resolution().x/1024.0)*
            ((double)layer->resolution().y/1024.0);
        unsigned int nt = 
            std::max
            (
                (unsigned int)nTiles*
                (unsigned int)(layerSize/largestLayerSize),
                1u
            );
        layer->setRenderingTilesNumber(nt);
    }
}

//----------------------------------------------------------------------------//

RenderResult App::renderShaders()
{
    static bool clearTarget = true;
    bool renderFrame = 
        !renderState.isPaused || 
        renderState.toggles.stepToNextFrame;
    bool frameRendered = true;
    vir::Framebuffer* target = nullptr;
    unsigned int nRenderPasses = 1u;
    if (exportState.isActive)
    {
        target = exportState.framebuffer.get();
        nRenderPasses = exportState.nRenderPassesOfCurrentFrame();
    }
    unsigned int iRenderPass = renderState.passIndex;

    // Marked here, right before submission, rather than in update, which runs
    // after this: values are read on submission, so whatever sets the toggle
    // before rendering (e.g., the GUI, beginExport) reaches the GPU this frame
    auto& su = *(sharedUniforms);

    // The following was devised to make iUserAction work when tiled rendering
    // is enabled.
    // A user action since the last render makes the iUserAction uniform true
    // for as many rendered frames as there are rendering tiles, so that each
    // tile is rendered once with it (i.e., for one frame without tiles), a new
    // user action restarting the count
    if (su.iUserAction)
    {
        su.iUserAction = false;
        su.nUserActionRendersLeft = std::max(renderState.nTiles, 1u);
    }
    bool userAction = su.nUserActionRendersLeft > 0;
    if (userAction && renderFrame)
        --su.nUserActionRendersLeft;
    if (userAction != su.iUserActionValue)
    {
        su.iUserActionValue = userAction;
        su.fragment.uniformBuffer->markUniformForSubmission
        (
            su.iUserActionUniform.get()
        );
    }

    if (su.toggles.updateDataRangeII)
    {
        su.fragment.uniformBuffer->markContiguousUniformsForSubmission
        (
            su.iUserActionUniform.get(),
            su.iMouseUniform.get()
        );
        su.toggles.updateDataRangeII = false;
    }
    sharedUniforms->vertex.uniformBuffer->submitUniforms();
    sharedUniforms->fragment.uniformBuffer->submitUniforms();

    if (renderFrame)
    {
        if (target != nullptr && iRenderPass == 0) // I.e., if exporting
        {
            for (auto& layer : layers) // Apply clear policy
            {
                switch (layer->exportSettings.clearPolicy)
                {
                case Layer::ExportSettings::FramebufferClearPolicy::
                    None :
                    continue;
                case Layer::ExportSettings::FramebufferClearPolicy::
                    ClearOnFirstFrameExport:
                    if (exportState.frameIndex == 0)
                        layer->clearFramebuffers();
                    break;
                case Layer::ExportSettings::FramebufferClearPolicy::
                    ClearOnEveryFrameExport:
                    if (iRenderPass == 0)
                        layer->clearFramebuffers();
                    break;
                }
            }
        }

        clearTarget = true;
        for (auto& layer : layers)
        {
            layer->renderShader(target, clearTarget);
            // At the end of this loop, the status of clearTarget will 
            // represent whether the main window has been cleared of its 
            // contents at least once (true if NOT cleared at least once)
            if 
            (
                clearTarget &&
                layer->renderingTarget() != 
                    Layer::RenderState::Target::InternalFramebuffer
            )
                clearTarget = false;
        }

        bool nextRenderPass = false;
        // If tiled renderState is enabled, it means that the previous render loop
        // has rendered only the i-th tile of each layer (in pratice, this is 
        // achieved by renderState over a quad that covers only a portion of the
        // renderState target). Here, the index of the tile to be rendered is
        // advanced. The frame is considered fully rendered only if all tiles
        // have been rendered. During exports, tiled renderState is automatically
        // disabled in the exporter setup phase
        if (renderState.isTiledRenderingEnabled)
        {
            if 
            (
                ++renderState.tileIndex == 
                renderState.nTiles
            )
            {
                renderState.tileIndex = 0;
                nextRenderPass = true;
            }
            else
                frameRendered = false;
        }
        else
            nextRenderPass = true;
        
        if (nextRenderPass)
        {
            if (renderState.passIndex < nRenderPasses-1)
                ++renderState.passIndex;
            else
                renderState.passIndex = 0;
            sharedUniforms->fragment.uniformBuffer->markUniformForSubmission
            (
                sharedUniforms->iRenderPassUniform.get()
            );
        }
    }
    else
        frameRendered = false;

    // If the window has not been cleared at least once, or if I am not
    // renderState to the window at all (i.e., if renderTarget != nullptr, which 
    // is only true during exports), then render a dummy/void/blank window, 
    // simply to avoid visual artifacts when nothing is renderState to the main
    // window. Both the blank shader and quad are managed statically here, for
    // convenience
    if (frameRendered && (clearTarget || target != nullptr))
    {
        static std::unique_ptr<vir::Quad> blankQuad(new vir::Quad(1, 1, 0));
        auto viewport = Helpers::normalizedWindowResolution();
        blankQuad->update(viewport.x, viewport.y, 0);
        auto constructBlankShader = [this]()
        {
            auto shader = 
                vir::Shader::create
                (
                    Layer::vertexShaderSource(*sharedUniforms),
                    vir::Shader::currentContextShadingLanguageDirectives() +
R"(out vec4 fragColor;
in     vec2 qc;
in     vec2 tc;
void main(){fragColor = vec4(0, 0, 0, .5);})",
                    vir::Shader::ConstructFrom::SourceCode
                );
            shader->bindUniformBlock
            (
                sharedUniforms->fragment.uniformBuffer->name(),
                sharedUniforms->fragment.uniformBufferBindingPoint
            );
            shader->bindUniformBlock
            (
                sharedUniforms->vertex.uniformBuffer->name(),
                sharedUniforms->vertex.uniformBufferBindingPoint
            );
            return shader;
        };
        static auto blankShader = constructBlankShader();
        vir::Renderer::instance()->submit
        (
            *blankQuad.get(), 
            blankShader.get()
        );
    }
    return RenderResult
    {
        iRenderPass == nRenderPasses-1, 
        frameRendered
    };
}

//----------------------------------------------------------------------------//

// True if resource is the resource of layer
static bool isResourceOfLayer(const Resource* resource, const Layer* layer)
{
    return
        layer != nullptr &&
        resource->type() == Resource::Type::Framebuffer &&
        static_cast<const LayerResource*>(resource)->layer().get() == layer;
}

//----------------------------------------------------------------------------//

void App::addLayerToResources(WPtr<Layer> layer)
{
    for (auto& resource : resources)
    {
        if (isResourceOfLayer(resource.get(), layer.get()))
            return;
    }
    // A layer that is not a resource yet might have the name of one (e.g., a
    // texture named after it while it was not rendering to a framebuffer, or
    // in projects saved before names were unique across layers and resources)
    std::string name0 = layer->name();
    if (layer->enforceUniqueName())
        StatusBar::queueTemporaryMessage
        (
            "Layer '"+name0+"' renamed to '"+layer->name()+
            "', as a resource has the same name",
            3*StatusBar::defaultMessageDuration
        );
    UPtr<Resource>& resource = 
        resources.emplace_back(LayerResource::create(layer));
    resource->setName(layer->namePtr());
}

//----------------------------------------------------------------------------//

void App::removeLayerFromResources(WPtr<Layer> layer)
{
    for (int i=0; i<(int)resources.size(); i++)
    {
        if (!isResourceOfLayer(resources[i].get(), layer.get()))
            continue;
        resources.erase(resources.begin()+i);
        return;
    }
}

//----------------------------------------------------------------------------//

bool App::isLayerOrResourceNameInUse
(
    const std::string& name,
    const Layer* skipLayer,
    const Resource* skipResource
) const
{
    for (auto& layer : layers)
    {
        if (layer.get() != skipLayer && layer->name() == name)
            return true;
    }
    for (auto& resource : resources)
    {
        if
        (
            resource.get() == skipResource ||
            isResourceOfLayer(resource.get(), skipLayer)
        )
            continue;
        if (resource->name() == name)
            return true;
    }
    return false;
}

//----------------------------------------------------------------------------//

bool App::isUniformNameInUse
(
    const std::string& name,
    const Uniform* uniform,
    bool isShared
) const
{
    if (name.empty())
        return false;
    const Uniform* resolutionUniform =
        uniform->resourceResolutionUniform().get();
    auto isInUse = [this, uniform, resolutionUniform, isShared]
    (
        const std::string& candidate
    )
    {
        auto isInUseIn = [uniform, resolutionUniform, &candidate]
        (
            const UniformContainer& uniformContainer
        )
        {
            for (auto& u : uniformContainer.uniforms)
            {
                if
                (
                    u.get() != uniform &&
                    u.get() != resolutionUniform &&
                    u->name() == candidate
                )
                    return true;
            }
            return false;
        };
        if (isInUseIn(sharedUniforms->fragment))
            return true;
        for (auto& layer : layers)
        {
            if (!isShared && &layer->fragment != uniform->owner())
                continue;
            if (isInUseIn(layer->fragment))
                return true;
        }
        return false;
    };
    return
        isInUse(name) ||
        (resolutionUniform != nullptr && isInUse(name+"Resolution"));
}

//----------------------------------------------------------------------------//

void App::assignResourceToUniform
(
    const UPtr<Resource>& resource, 
    UPtr<Uniform>& uniform
)
{
    bool recompileShaders = false;
    auto resource0 = uniform->getValuePtr<Resource>();
    if (resource0 != nullptr)
    {
        recompileShaders = Resource::changesUniformDeclaration
        (
            *uniform,
            resource0->internalFormat(),
            resource->internalFormat()
        );
    }
    else if (uniform->name().size() > 0)
        recompileShaders = true;
    deferredActionBuffer.add
    (
        [this, &resource, &uniform, recompileShaders]()
        {
            uniform->setResourcePtr(resource);
            if (recompileShaders)
            {
                for (auto& layer : layers)
                    layer->compileShader();
            }
        }
    );
    sharedUniforms->iUserAction = true;
    sharedUniforms->toggles.updateDataRangeII = true;
}

//----------------------------------------------------------------------------//

void App::toggleKeyboardInputs()
{
    sharedUniforms->isKeyboardInputEnabled = 
        !sharedUniforms->isKeyboardInputEnabled;
    auto eventManager = GPtr<EventManager>::get();
    if (sharedUniforms->isKeyboardInputEnabled)
    {
        eventManager->resumeEventReception(vir::Event::Type::KeyPress);
        eventManager->resumeEventReception(vir::Event::Type::KeyRelease);
    }
    else
    {
        eventManager->pauseEventReception(vir::Event::Type::KeyPress);
        eventManager->pauseEventReception(vir::Event::Type::KeyRelease);
    }
}

//----------------------------------------------------------------------------//

void App::toggleMouseInputs()
{
    // Mouse-related event-reception not 'really' paused as it does some 
    // important pre-processing required to possibly block input propagation 
    // to the input camera
    sharedUniforms->isMouseInputEnabled = 
        !sharedUniforms->isMouseInputEnabled;
}

//----------------------------------------------------------------------------//

void App::toggleCameraMouseInputs()
{
    auto& su = *(sharedUniforms);
    auto& camera = su.shaderCamera.dynamicDowncastTo<vir::InputCamera>();
    su.isCameraMouseInputEnabled = !su.isCameraMouseInputEnabled;
    if (su.isCameraMouseInputEnabled)
        camera->resumeEventReception(vir::Event::Type::MouseMotion);
    else
        camera->pauseEventReception(vir::Event::Type::MouseMotion);
}

//----------------------------------------------------------------------------//

void App::toggleCameraKeyboardInputs()
{
    auto& su = *(sharedUniforms);
    auto& camera = su.shaderCamera.dynamicDowncastTo<vir::InputCamera>();
    su.isCameraKeyboardInputEnabled = !su.isCameraKeyboardInputEnabled;
    if (su.isCameraKeyboardInputEnabled)
        camera->resumeEventReception(vir::Event::Type::KeyPress);
    else
        camera->pauseEventReception(vir::Event::Type::KeyPress);
}

//----------------------------------------------------------------------------//

void App::setMouseInputsClamped(bool flag)
{
    auto& su = *(sharedUniforms);
    su.isMouseInputClampedToWindow = flag;
    if (flag)
    {
        su.iMouse.x = 
            std::max(std::min(su.iMouse.x, su.iResolution.x), 0.f);
        su.iMouse.y = 
            std::max(std::min(su.iMouse.y, su.iResolution.y), 0.f);
    }
    su.toggles.updateDataRangeII = true;
}

//----------------------------------------------------------------------------//

void App::setMouseCaptured(bool flag)
{
    auto window = vir::Window::instance();
    auto eventManager = vir::GlobalPtr<EventManager>::get();
    static std::string mouseCapturedMessage = 
        "Mouse cursor captured by window (press ESC to free)";
    if (!flag)
    {
        window->setCursorStatus(vir::Window::CursorStatus::Normal);
        StatusBar::removeMessageFromQueue(mouseCapturedMessage);
        StatusBar::queueTemporaryMessage("Mouse cursor freed");
    }
    if (flag)
    {
        auto position = 
            vir::Window::instance()->position
            (
                vir::Window::PositionOf::Center
            );
        auto pauseForOneBroadcast = []
        (
            vir::Event::Receiver* receiver, 
            vir::Event::Type type
        )
        {
            if (!receiver->isEventReceptionPaused(type))
                receiver->pauseEventReception(type, 1);
        };
        pauseForOneBroadcast(eventManager, vir::Event::Type::MouseMotion);
        pauseForOneBroadcast(eventManager, vir::Event::Type::MouseButtonPress);
        pauseForOneBroadcast(eventManager, vir::Event::Type::MouseButtonRelease);
        pauseForOneBroadcast
        (
            (vir::InputCamera*)sharedUniforms->shaderCamera.get(), 
            vir::Event::Type::MouseMotion
        );
        window->setCursorStatus(vir::Window::CursorStatus::Hidden);
        vir::InputState::instance()->setMousePositionNativeOS
        (
            vir::MousePosition(position), 5
        );
        vir::Event::Broadcaster::instance()->broadcastNativeQueue();
        window->setCursorStatus(vir::Window::CursorStatus::Captured);
        vir::InputState::instance()->leftMouseButtonClickNativeOS(5);
        vir::Event::Broadcaster::instance()->broadcastNativeQueue();
        StatusBar::queueMessage(mouseCapturedMessage);
    }

}

//----------------------------------------------------------------------------//

void App::updateLayersDueToUniformTypeOrNameChanged
(
    UPtr<Uniform>& uniform, 
    bool recompileShaders
)
{
    auto updateLayer = [this, &uniform, &recompileShaders]
    (
        Layer* layer
    )
    {
        if 
        (
            std::find // I.e., if not already in uncompiledUniforms
            (
                layer->cache.uncompiledUniforms.begin(), 
                layer->cache.uncompiledUniforms.end(), 
                uniform.get()
            ) == layer->cache.uncompiledUniforms.end()
        )
            layer->cache.uncompiledUniforms.emplace_back(uniform.getWeak());
        for (auto& u : layer->cache.uncompiledUniforms)
        {
            if (u->name().size() == 0)
                continue;
            layer->hasUncompiledEdits = true;
            if (recompileShaders)
                layer->compileShader();
            break;
        }
    };
    if (uniform->isSharedByUser)
    {
        for (auto& layer : layers)
        {
            updateLayer(layer.get());
        }
    }
    else
    {
        for (auto& layer : layers)
        {
            if (&layer->fragment != uniform->owner())
                continue;
            updateLayer(layer.get());
            break;
        }
    }
}

//----------------------------------------------------------------------------//

void App::updateLayersDueToUniformDeletion(UPtr<Uniform>& uniform)
{
    // TODO Check if setting hasUncompiledEdits within the deferred action does
    // not change anything, and if so, make the code more compact
    if (uniform->isSharedByUser)
    {
        /*for (auto& layer : layers)
        {
            layer->hasUncompiledEdits = true;
        }*/
        deferredActionBuffer.add
        (
            [&uniform, this]()
            {
                uniform->deleteSelf();
                for (auto& layer : layers)
                {
                    layer->compileShader();
                }
            }
        );
    }
    else
    {
        Layer* layer = nullptr;
        for (auto& l : layers)
        {
            if (&l->fragment != uniform->owner())
                continue;
            layer = l.get();
            break;
        }
        if (layer == nullptr)
            return; // Impossible by design, still
        layer->hasUncompiledEdits = true;
        deferredActionBuffer.add
        (
            [&uniform, layer]()
            {
                uniform->deleteSelf();
                layer->compileShader();
            }
        );
    }
}

}
