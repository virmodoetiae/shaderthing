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

#include "thirdparty/stb/stb_image_write.h"

#include "vir/include/vir.h"

#include "shaderthing/include/app.h"
#include "shaderthing/include/bytedata.h"
#include "shaderthing/include/eventmanager.h"
#include "shaderthing/include/filedialog.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/objectio.h"
#include "shaderthing/include/postprocess.h"
#include "shaderthing/include/resource.h"
#include "shaderthing/include/sharedstorage.h"
#include "shaderthing/include/shareduniforms.h"
#include "shaderthing/include/statusbar.h"
#include "shaderthing/include/texteditor.h"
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
    scaleColor(ImGuiCol_Tab, .8);
    scaleColor(ImGuiCol_TabActive, 1.05);
    scaleColor(ImGuiCol_TabHovered, 1.05);
    // ImGui's own modal dimming is disabled, as it is applied to all viewports,
    // including the main window, where it would accumulate when tiled
    // rendering is enabled. Modals dim their parent windows only instead, via
    // Helpers::dimPopupParentWindow
    ImGui::GetStyle().Colors[ImGuiCol_ModalWindowDimBg].w = 0.f;
    
    // Font setup
    auto& font = font_;
    float baseFontSize = 26.f;
    font.imFontConfig.PixelSnapH = true;
    font.imFontConfig.OversampleV = 3.0;
    font.imFontConfig.OversampleH = 3.0;
    font.imFontConfig.RasterizerMultiply = 1.0;
    // The 26-36.5 ratio between Western writing systems' characters and
    // Asian logograms/characters is set so that the latter are (almost)
    // exactly twice as wide as the former, for readability, valid for the
    // selected fonts at hand
    if (firstTime)
    {
        font.imFont = io.Fonts->AddFontFromMemoryCompressedTTF
        (
            (void*)ByteData::Font::CousineRegularData,
            ByteData::Font::CousineRegularSize, 
            baseFontSize,
            &font.imFontConfig,
            io.Fonts->GetGlyphRangesDefault()
        );
        font.imFontConfig.MergeMode = true;
        font.imFontConfig.RasterizerMultiply = 1.25;
        io.Fonts->AddFontFromMemoryCompressedTTF
        (
            (void*)ByteData::Font::CousineRegularData, 
            ByteData::Font::CousineRegularSize,
            baseFontSize,
            &font.imFontConfig,
            io.Fonts->GetGlyphRangesCyrillic()
        );
        io.Fonts->AddFontFromMemoryCompressedTTF
        (
            (void*)ByteData::Font::CousineRegularData, 
            ByteData::Font::CousineRegularSize,
            baseFontSize,
            &font.imFontConfig,
            io.Fonts->GetGlyphRangesGreek()
        );
        // Additional symbols (less/greater than or equal to)
        static const ImWchar symbolRanges[] = {0x2264, 0x2265, 0};
        io.Fonts->AddFontFromMemoryCompressedTTF
        (
            (void*)ByteData::Font::CousineRegularData, 
            ByteData::Font::CousineRegularSize,
            baseFontSize,
            &font.imFontConfig,
            symbolRanges
        );

        // Font icons from FontAwesome5 (free)
        float iconFontSize = baseFontSize*2.f/3.f;
        static const ImWchar iconRanges[] = {ICON_MIN_FA, ICON_MAX_16_FA, 0};
        ImFontConfig iconConfig; 
        iconConfig.MergeMode = true; 
        iconConfig.PixelSnapH = true; 
        iconConfig.GlyphMinAdvanceX = iconFontSize;
        io.Fonts->AddFontFromMemoryCompressedTTF
        ( 
            (void*)ByteData::Font::FontAwesome5FreeSolid900Data, 
            ByteData::Font::FontAwesome5FreeSolid900Size, 
            iconFontSize,
            &iconConfig, 
            iconRanges
        );
        io.Fonts->Build();
    }
    font.imFont->Scale = 0.6;
    font.scale = &font.imFont->Scale;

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
        if 
        (
            renderState.passIndex == 
            exportState.nRenderPasses-1
        )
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
    
    // Data range I is always updated, data range III is updated on the spot
    // in setResolution, the keyboard data range is updated on the spot in
    // onReceive(KeyPressEvent/KeyReleaseEvent)
    su.fragment.uniformBuffer->markContiguousUniformsForSubmission
    (
        su.iFrameUniform.get(), 
        su.iRandomUniform.get()
    );
    if (su.toggles.updateDataRangeII)
    {
        su.fragment.uniformBuffer->markContiguousUniformsForSubmission
        (
            su.iUserActionUniform.get(), 
            su.iMouseUniform.get()
        );
        su.toggles.updateDataRangeII = false;
    }

    if (su.iUserAction) // Always reset
    {
        su.toggles.updateDataRangeII = true;
        su.iUserAction = false;
    }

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

    es.cache.wasVSyncEnabledBeforeExport = vir::Window::instance()->VSync();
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
        
        vir::Window::instance()->setVSync(es.cache.wasVSyncEnabledBeforeExport);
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
    if (layers.size() == 0)
        return;
    nTiles = std::max(nTiles, 1);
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
        nRenderPasses = exportState.nRenderPasses;
    }
    unsigned int iRenderPass = renderState.passIndex;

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
                    if (renderState.passIndex == 0)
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

void App::addLayerToResources(WPtr<Layer> layer)
{
    for (int i=0; i<(int)resources.size(); i++)
    {
        UPtr<Resource>& resource = resources[i];
        if (resource->type() != Resource::Type::Framebuffer)
            continue;
        if (resource->name() == layer->name())
            return;
    }
    UPtr<Resource>& resource = 
        resources.emplace_back(LayerResource::create(layer));
    resource->setName(layer->namePtr());
}

//----------------------------------------------------------------------------//

void App::removeLayerFromResources(WPtr<Layer> layer)
{
    for (int i=0; i<(int)resources.size(); i++)
    {
        UPtr<Resource>& resource = resources[i];
        if (resource->type() != Resource::Type::Framebuffer)
            continue;
        if (resource->name() == layer->name())
        {
            resources.erase(resources.begin()+i);
            return;
        }
    }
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

bool App::saveTo
(
    const std::string& filepath, 
    bool triggeredByAutosave
)
{
    auto io = ObjectIO(filepath.c_str(), ObjectIO::Mode::Write);
    
    // Objects are written maintaining the same save file structure as the old
    // (i.e., v.0/1.x.x) ShaderThing to maintain compatibility

    io.write("UIScale", *font_.scale);
    io.write("autoSaveEnabled", project_.isAutoSaveEnabled);
    io.write("autoSaveInterval", project_.autoSaveInterval);
    io.write("vSyncEnabled", renderState.isVSyncEnabled);
    //
    io.writeObjectStart("resources");
    for (auto& resource : resources)
        resource->saveTo(io);
    io.writeObjectEnd();
    //
    auto& su = *(sharedUniforms);
    io.writeObjectStart("sharedUniforms");
    io.write("windowResolution", su.iResolution);
    io.write("exportWindowResolutionScale", exportState.outputResolutionScale);
    io.write("time", su.iTime);
    io.write("timePaused", 
        su.isTimePaused && su.isTimePausedBecauseRenderingPaused ? 
        false : su.isTimePaused);
    io.write("timeLooped", su.isTimeLooped);
    io.write("timeBounds", su.iTimeUniform->gui.bounds);
    io.write("randomGeneratorPaused", su.isRandomNumberGeneratorPaused);
    io.write("iWASD", su.shaderCamera->position());
    io.write("iWASDSensitivity", su.shaderCamera->keySensitivityRef());
    io.write("iWASDInputEnabled", su.isCameraKeyboardInputEnabled);
    io.write("iLook", su.shaderCamera->z());
    io.write("iLookSensitivity", su.shaderCamera->mouseSensitivityRef());
    io.write("iLookInputEnabled", su.isCameraMouseInputEnabled);
    io.write("iLookInputRequiresLMBHold", su.cameraMouseInputRequiresLMBHold);
    io.write("iMouseInputEnabled", su.isMouseInputEnabled);
    io.write("iMouseInputClampedToWindow", su.isMouseInputClampedToWindow);
    io.write("mouseInputRequiresLMBHold", su.mouseInputRequiresLMBHold);
    io.write("iKeyboardInputEnabled", su.isKeyboardInputEnabled);
    io.write("smoothTimeDelta", su.isTimeDeltaSmooth);
    io.write("resetTimeOnFrameCounterReset", su.isTimeResetOnFrameCounterReset);
    io.write("cursorStatus", 
        vir::Window::instance()->cursorStatus() == 
        vir::Window::CursorStatus::Captured);
    // Write custom user-made shared uniforms
    io.writeObjectStart("uniforms");
    for 
    (
        unsigned int i=su.userUniformsStartIndex; 
                     i<su.fragment.uniforms.size(); 
                     i++)
    {
        su.fragment.uniforms[i]->saveTo(io);
    }
    io.writeObjectEnd(); // End of uniforms
    io.writeObjectEnd(); // End of sharedUniforms
    // Write OpenGL extensions, tiled rendering settings, shared fragment source
    auto enabledExtensions = 
        vir::Shader::extensionsInCurrentContextShadingLanguageDirectives();
    if (enabledExtensions.size() > 0)
        io.write("graphicsExtensions", enabledExtensions);
    if (renderState.isTiledRenderingEnabled)
        io.write("nRenderingTiles", renderState.nTiles);
    auto sharedSource = Layer::sharedFragmentShaderSource();
    if (Layer::defaultSharedSource != sharedSource)
        io.write
        (
            "sharedFragmentSource", 
            sharedSource.c_str(), 
            sharedSource.size(), 
            true
        );
    sharedStorage->saveTo(io);
    //
    io.writeObjectStart("layers");
    for (auto& layer : layers)
    {
        layer->saveTo(io);
    }
    io.writeObjectEnd(); // End of layers

    io.writeObjectStart("exporter");
    auto& es = exportState;
    io.write("type", (int)es.type);
    io.write("outputFilepath", es.outputFilepath);
    io.write("outputFilepath", es.outputFilepath);
    io.write("nRenderPasses", es.nRenderPasses);
    io.write("areRenderPassesOnFirstFrameOnly", 
        es.areRenderPassesOnFirstFrameOnly);
    io.write("resetFrameCounterAfterExport", es.resetFrameCounterAfterExport);
    io.write("startTime", es.startTime);
    io.write("endTime", es.endTime);
    io.write("fps", es.fps);
    io.write("gifPaletteMode", (int)es.gifPaletteMode);
    io.write("gifPaletteBitDepth", es.gifPaletteBitDepth);
    io.write("gifAlphaCutoff", es.gifAlphaCutoff);
    io.write("gifDitherMode", (int)es.gifDitherMode);
    io.writeObjectEnd();

    PostProcess::saveStaticData(io);
    
    if (!io.writeContentsToDisk())
    {
        // Reset anyways so to avoid re-attempting an auto-save at every frame
        project_.timeSinceLastSave = 0;
        StatusBar::queueTemporaryMessage
        (
            "Could not save to '" + filepath + "', the file might be in use "
            "or read-only",
            3*StatusBar::defaultMessageDuration
        );
        return false;
    }

    project_.timeSinceLastSave = 0;
    project_.forceSaveAs = false;

    StatusBar::queueTemporaryMessage
    (
        triggeredByAutosave ? "Project auto-saved" : "Project saved",
        StatusBar::defaultMessageDuration,
        0xff25ff50
    );
    return true;
}

//----------------------------------------------------------------------------//

bool App::loadFrom
(
    const std::string& filepathOrData,
    bool fromMemory
)
{
    auto project =
        fromMemory ?
        ObjectIO(filepathOrData) :
        ObjectIO(filepathOrData.c_str(), ObjectIO::Mode::Read);
    if (!project.isValid())
        return false;
    project_ = {};

    *font_.scale = project.read<float>("UIScale");
    project_.isAutoSaveEnabled = project.readOrDefault<bool>
    (
        "autoSaveEnabled", 
        Project{}.isAutoSaveEnabled
    );
    project_.autoSaveInterval = project.readOrDefault<float>
    (
        "autoSaveInterval", 
        Project{}.autoSaveInterval
    );
    
    renderState = {};
    renderState.isVSyncEnabled = 
        project.readOrDefault<bool>("vSyncEnabled", true);
    auto window = vir::Window::instance();
    window->setVSync(renderState.isVSyncEnabled);
    std::string windowTitle = "ShaderThing - " + project_.filename;
    window->setTitle(windowTitle);

    // Load Resources ----------------------------------------------------------
    
    resources.clear();
    auto ioType = [](const ObjectIO& io)
    {
        auto typeName = io.read("type", false);
        for (auto entry : Resource::typeToName)
        {
            if (std::string(typeName) != std::string(entry.second))
                continue;
            return entry.first;
        }
        return Resource::Type();
    };
    auto ioResources = project.readObject("resources");

    // Resources that cannot be loaded (e.g., because of corrupted data) are
    // skipped, and any uniforms using them are left unassigned
    std::string failedResourceNames;
    auto addResource =
    [this, &failedResourceNames](UPtr<Resource>&& resource, const char* name)
    {
        if (resource.valid())
        {
            resources.emplace_back(std::move(resource));
            return;
        }
        if (!failedResourceNames.empty())
            failedResourceNames += ", ";
        failedResourceNames += "'" + std::string(name) + "'";
    };

    // First, load all resources of type Texture2D as these might be referenced
    // by AnimatedTexture2D or Cubemap resources
    for (auto ioResourceName : ioResources.members())
    {
        auto ioResource = ioResources.readObject(ioResourceName);
        auto type = ioType(ioResource);
        if (type != Resource::Type::Texture2D)
            continue;
        addResource
        (
            Texture2DResource::loadFrom(ioResource),
            ioResourceName
        );
    }
    // Then load all the remaining resources
    for (auto ioResourceName : ioResources.members())
    {
        auto ioResource = ioResources.readObject(ioResourceName);
        auto type = ioType(ioResource);
        switch (type)
        {
            default :
                continue;
            case Resource::Type::Texture3D :
                addResource
                (
                    Texture3DResource::loadFrom(ioResource),
                    ioResourceName
                );
                break;
            case Resource::Type::AnimatedTexture2D :
                addResource
                (
                    AnimatedTexture2DResource::loadFrom
                    (
                        ioResource,
                        resources
                    ),
                    ioResourceName
                );
                break;
            case Resource::Type::Cubemap :
                addResource
                (
                    CubemapResource::loadFrom(ioResource, resources),
                    ioResourceName
                );
                break;
        }
    }
    if (!failedResourceNames.empty())
        StatusBar::queueTemporaryMessage
        (
            "Could not load resource(s) " + failedResourceNames,
            3*StatusBar::defaultMessageDuration
        );

    // Load SharedUniforms -----------------------------------------------------

    glm::vec2 outputResolution;
    float outputResolutionScale = 1.0;
    sharedUniforms.reset();
    sharedUniforms = vir::makeUnique<SharedUniforms>();
    sharedUniforms->initialize(renderState, exportState);
    auto su = sharedUniforms.get();
    auto ioSu = project.readObject("sharedUniforms");
    auto resolution = (glm::ivec2)ioSu.read<glm::vec2>("windowResolution");
    if (ioSu.hasMember("exportWindowResolutionScale"))
        outputResolutionScale = ioSu.read<float>("exportWindowResolutionScale");
    outputResolution = outputResolutionScale * (glm::vec2)resolution  + .5f;
    setWindowResolution(resolution, false);
    su->iTime = ioSu.read<float>("time");
    su->iTimeUniform->gui.bounds = ioSu.read<glm::vec2>("timeBounds");
    su->iWASD = ioSu.read<glm::vec3>("iWASD");
    su->iLook = ioSu.read<glm::vec3>("iLook");
    su->isTimePaused = ioSu.read<bool>("timePaused");
    su->isTimeLooped = ioSu.read<bool>("timeLooped");
    su->isTimeDeltaSmooth = 
        ioSu.readOrDefault<bool>("smoothTimeDelta", false);
    su->isTimeResetOnFrameCounterReset = 
        ioSu.read<bool>("resetTimeOnFrameCounterReset");
    su->isRandomNumberGeneratorPaused = 
        ioSu.readOrDefault<bool>("randomGeneratorPaused", false);
    su->shaderCamera->setDirection(su->iLook);
    su->shaderCamera->setPosition(su->iWASD);
    su->shaderCamera->setKeySensitivity(ioSu.read<float>("iWASDSensitivity"));
    su->shaderCamera->setMouseSensitivity(ioSu.read<float>("iLookSensitivity"));
    su->shaderCamera->update();
    if (!ioSu.read<bool>("iWASDInputEnabled"))
        toggleCameraKeyboardInputs();
    if (!ioSu.read<bool>("iLookInputEnabled"))
        toggleCameraMouseInputs();
    su->cameraMouseInputRequiresLMBHold = 
        ioSu.readOrDefault<bool>("iLookInputRequiresLMBHold", true);
    if (!ioSu.read<bool>("iMouseInputEnabled"))
        toggleMouseInputs();
    setMouseInputsClamped
    (
        ioSu.readOrDefault<bool>("iMouseInputClampedToWindow", false)
    );
    su->mouseInputRequiresLMBHold = 
        ioSu.readOrDefault<bool>("mouseInputRequiresLMBHold", true);
    if (!ioSu.read<bool>("iKeyboardInputEnabled"))
        toggleKeyboardInputs();
    
    if (ioSu.readOrDefault<bool>("cursorStatus", false))
        setMouseCaptured(true);
    std::map<Uniform*, std::string> uninitializedSharedResourceLayers = {};
    Uniform::loadAllFrom
    (
        ioSu,
        &su->fragment,
        resources,
        uninitializedSharedResourceLayers
    );
    su->toggles.updateDataRangeII = true;

    // Load Layers -------------------------------------------------------------

    // Clear state
    layers.clear();

    if (project.hasMember("graphicsExtensions"))
    {
        std::vector<std::string> enabledExtensions = 
            project.read<std::vector<std::string>>("graphicsExtensions");
        for (auto& extension : enabledExtensions)
            vir::Shader::
            setExtensionStatusInCurrentContextShadingLanguageDirectives
            (
                extension, 
                true
            );
    }

    if (project.hasMember("sharedFragmentSource"))
        Layer::resetSharedSourceEditor
        (
            project.read("sharedFragmentSource", false)
        );
    else
        Layer::resetSharedSourceEditor();

    sharedStorage = SharedStorage::loadFrom(project);
    
    auto ioLayers = project.readObject("layers");
    unsigned int layerId = 0;
    for (auto ioLayerName : ioLayers.members())
    {   
        auto ioLayer = ioLayers.readObject(ioLayerName);
        layers.emplace_back
        (
            Layer::loadFrom(ioLayer, layerId++, *this)
        );
    };

    // Some layers might use other layers as resource uniforms. However, if
    // layer I using layer J as a resource uniform is created before layer J,
    // the uniform value (i.e., the ptr to the resource-type layer) cannot be
    // initialized because J has not been created yet. This bookkeping is
    // done within Layer::loadFrom(), and it populates 
    // layer->cache.uninitializedResourceLayers. After all layers have been
    // loaded, the proceed with re-establishing dependencies for resource
    // uniforms that consist of layers.
    for (auto& layer : layers)
    {
        for (auto& entry : layer->cache.uninitializedResourceLayers)
        {
            auto* uniform = entry.first;
            auto& layerName = entry.second;
            for (auto& resource : resources)
            {
                if (resource->name() != layerName)
                    continue;
                uniform->setResourcePtr(resource);
            }
        }
        layer->cache.uninitializedResourceLayers.clear();
    }

    // Repeat for shared resource layers
    for (auto& entry : uninitializedSharedResourceLayers)
    {
        auto* uniform = entry.first;
        auto& layerName = entry.second;
        for (auto& resource : resources)
        {
            if (resource->name() != layerName)
                continue;
            uniform->setResourcePtr(resource);
        }
    }
    uninitializedSharedResourceLayers.clear();

    // Reset the lists of layers using each image- or sampler-type resource
    // within each resource
    for (auto& layer : layers)
    {
        for (auto& uniform : layer->fragment.uniforms)
        {
            if 
            (
                uniform->type() == Uniform::Type::Sampler2D ||
                uniform->type() == Uniform::Type::Sampler3D ||
                uniform->type() == Uniform::Type::SamplerCube ||
                uniform->type() == Uniform::Type::Image2D ||
                uniform->type() == Uniform::Type::Image3D ||
                uniform->type() == Uniform::Type::ImageCube
            )
            {
                auto resource = uniform->getValuePtr<Resource>();
                if (resource != nullptr)
                {
                    if (!resource->isUsedByUniform(uniform.get()))
                        resource->addClientUniform(uniform.get());
                }
            }
        }
    }

    // Compile all layer shaders after dependencies have been re-established
    for (auto& layer : layers)
    {
        // If the project was saved in a state such that the shader has 
        // compilation errors, then initialize the shader with the blank shader 
        // source (back-end-only, the user will still see the source of the 
        // saved shader with the  usual list of compilation errors and markers).
        // This is what the last flag is for
        layer->compileShader(true);
    }

    for (auto& u : sharedUniforms->fragment.uniforms)
    {
        u->markForSubmissionToAllClientBuffers();
    }
    for (auto& layer : layers)
    {
        for (auto& u : layer->fragment.uniforms)
        {
            u->markForSubmissionToAllClientBuffers();
        }
    }

    // Reset tiled rendering
    unsigned int nTiles = 
        project.readOrDefault<unsigned int>("nRenderingTiles", 1);
    setRenderingTiles(nTiles);

    // Load PostProcess custom data, if any
    PostProcess::loadStaticData(project);

    // Load Exporter -----------------------------------------------------------
    exportState = ExportState();
    exportState.gifEncoder = vir::makeUnique<vir::GifEncoder>();
    if (!project.hasMember("exporter"))
        return true;
    auto ioExport = project.readObject("exporter");
    exportState.type = (ExportType)ioExport.read<int>("type");
    exportState.outputResolution = outputResolution;
    exportState.outputResolutionScale = outputResolutionScale;
#define READ_ITEM(Name, Type)                                                 \
    exportState.Name = ioExport.readOrDefault<Type>(TO_STRING(Name),          \
                                                    exportState.Name);
#define READ_ITEM2(Name, Type, Type2)                                         \
    exportState.Name = (Type2)(ioExport.readOrDefault<Type>(TO_STRING(Name),  \
                                              (Type)exportState.Name));
    READ_ITEM(outputFilepath, std::string)
    READ_ITEM(nRenderPasses, int)
    READ_ITEM(areRenderPassesOnFirstFrameOnly, bool)
    READ_ITEM(resetFrameCounterAfterExport, bool)
    READ_ITEM(startTime, float)
    READ_ITEM(endTime, float)
    READ_ITEM(fps, float)
    READ_ITEM2(gifPaletteMode, int, PaletteMode)
    READ_ITEM(gifPaletteBitDepth, int)
    READ_ITEM(gifAlphaCutoff, int)
    READ_ITEM2(gifDitherMode, int, DitherMode)
    return true;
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
            if (&layer->fragment == uniform->owner())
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

//----------------------------------------------------------------------------//

void App::onLoadCallback()
{
    if
    (
        FileDialog::instance().runOpenFileDialog
        (
            "Open project",
            {"ShaderThing file (*.stf)", "*.stf *.stf.bak"},
            "."
        )
    )
    {
        deferredActionBuffer.add
        (
            [this]()
            {
                if (!FileDialog::instance().hasSelection()) // Cancelled
                    return;
                auto filepath = FileDialog::instance().selection().front();
                FileDialog::instance().clearSelection();
                // On failure, the current project (and its filepath, used by
                // auto-saving) is left untouched
                if (!loadFrom(filepath, false))
                {
                    StatusBar::queueTemporaryMessage
                    (
                        "Could not load '" + Helpers::filename(filepath) +
                        "': the file cannot be read or is not a valid "
                        "project file",
                        3*StatusBar::defaultMessageDuration
                    );
                    return;
                }
                project_.forceSaveAs = true;
                project_.filepath = // Trim .bak if applicable
                    (
                        filepath.size() >= 4 && 
                        filepath.substr(filepath.size() - 4) == ".bak"
                    ) ? 
                    filepath.substr(0, filepath.size() - 4) : 
                    filepath;
                project_.filename = Helpers::filename
                (
                    project_.filepath
                );
                vir::Window::instance()->setTitle
                (
                    "ShaderThing - " + project_.filename
                );
            },
            [this](){return !FileDialog::instance().isOpen();}
        );
    }
}

//----------------------------------------------------------------------------//

void App::onSaveAsCallback()
{
    if
    (
        FileDialog::instance().runSaveFileDialog
        (
            "Save project",
            {"ShaderThing file (*.stf)", "*.stf"},
            project_.filepath.size() == 0 ? 
            project_.filename.c_str() :
            project_.filepath.c_str()
        )
    )
    {
        deferredActionBuffer.add
        (
            [this]()
            {
                if (!FileDialog::instance().hasSelection()) // Cancelled
                    return;
                auto filepath = FileDialog::instance().selection().front();
                FileDialog::instance().clearSelection();
                if (!saveTo(filepath))
                    return;
                // Further saves (and auto-saves) go to the new file
                project_.filepath = filepath;
                project_.filename = Helpers::filename(filepath);
                vir::Window::instance()->setTitle
                (
                    "ShaderThing - " + project_.filename
                );
            },
            [this](){return !FileDialog::instance().isOpen();}
        );
    }
}

//----------------------------------------------------------------------------//

void App::onSaveCallback()
{
    if (project_.filepath.size() == 0 || project_.forceSaveAs)
        onSaveAsCallback();
    else
        deferredActionBuffer.add([this](){saveTo(project_.filepath);});
}

}