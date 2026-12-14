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

#include "vir/include/vir.h"

#include "shaderthing/include/app.h"
#include "shaderthing/include/filedialog.h"
#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/objectio.h"
#include "shaderthing/include/postprocess.h"
#include "shaderthing/include/resource.h"
#include "shaderthing/include/sharedstorage.h"
#include "shaderthing/include/shareduniforms.h"
#include "shaderthing/include/statusbar.h"
#include "shaderthing/include/uniform.h"

namespace ShaderThing
{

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
    io.write("legacyRenderingEnabled", font_.isLegacyRenderingEnabled);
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
    font_.isLegacyRenderingEnabled =
        project.readOrDefault<bool>("legacyRenderingEnabled", true);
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
            [](){return FileDialog::instance().isDone();}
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
            [](){return FileDialog::instance().isDone();}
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
