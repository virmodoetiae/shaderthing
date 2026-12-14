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
#include "shaderthing/include/eventmanager.h"
#include "shaderthing/include/layer.h"
#include "shaderthing/include/shareduniforms.h"

namespace ShaderThing
{

//----------------------------------------------------------------------------//

EventManager::EventManager(App& app) : app_(app) 
{
    tuneIntoEventBroadcaster();
    
    // Receive MouseMotion event before the vir::InputCamera in
    // app.sharedUniforms.shaderCamera. This is necessary to enable the
    // functionality controlled by the cameraMouseInputRequiresLMBHold flag
    setEventReceiverPriority
    (
        vir::Event::Type::MouseMotion, 
        VIR_CAMERA_PRIORITY-1
    );
    setEventReceiverPriority
    (
        vir::Event::Type::MouseButtonPress, 
        VIR_IMGUI_PRIORITY-1
    );
    setEventReceiverPriority
    (
        vir::Event::Type::MouseButtonRelease, 
        VIR_IMGUI_PRIORITY-1
    );
    setEventReceiverPriority
    (
        vir::Event::Type::KeyPress, 
        VIR_IMGUI_PRIORITY-1
    );
    setEventReceiverPriority
    (
        vir::Event::Type::KeyRelease, 
        VIR_IMGUI_PRIORITY-1
    );
}

//----------------------------------------------------------------------------//

void EventManager::onReceive(vir::Event::WindowResizeEvent& event)
{
    if (event.width == 0 || event.height == 0)
    {
        event.handled = true;
        return;
    }
    glm::ivec2 resolution{event.width, event.height};
    app_.setWindowResolution(resolution, true);
    event.width = resolution.x;
    event.height = resolution.y;

    app_.exportState.cache.outputResolutionChanged = true;

    for (auto& layer : app_.layers)
    {
        layer->setResolution
        (
            resolution, 
            true
        );
    }
}

//----------------------------------------------------------------------------//

void EventManager::onReceive(vir::Event::MouseButtonPressEvent& event)
{
    auto& su = *(app_.sharedUniforms);
    if (!su.isCameraMouseInputEnabled)
        event.handled = true; // Prevent propagation to vir::InputCamera
    if (!su.isMouseInputEnabled)
        return;
    glm::vec4 mouse = 
    {
        event.x,
        su.iResolution.y-event.y,
        su.iMouse.x,
        -su.iMouse.y
    };
    if (su.isMouseInputClampedToWindow)
    {
        mouse.x = std::max(std::min(mouse.x, su.iResolution.x), 0.f);
        mouse.y = std::max(std::min(mouse.y, su.iResolution.y), 0.f);
    }
    if (su.iMouse == mouse)
        return;
    su.iUserAction = true;
    su.iMouse = mouse;
    su.fragment.uniformBuffer->markUniformForSubmission(su.iUserActionUniform.get());
    su.fragment.uniformBuffer->markUniformForSubmission(su.iMouseUniform.get());
    //su.updateDataRangeII = true;
}

//----------------------------------------------------------------------------//

void EventManager::onReceive(vir::Event::MouseMotionEvent& event)
{
    auto& su = *(app_.sharedUniforms);
    bool LMBClicked = 
        vir::InputState::instance()->mouseButtonState(VIR_MOUSE_BUTTON_1)
        .isClicked();
    if 
    (
        !su.isCameraMouseInputEnabled || 
        (su.cameraMouseInputRequiresLMBHold && !LMBClicked)
    )
        event.handled = true; // Prevent propagation to vir::InputCamera
    if 
    (
        !su.isMouseInputEnabled || 
        (su.mouseInputRequiresLMBHold && !LMBClicked)
    )
        return;
    glm::vec4 mouse = 
    {
        event.x,
        su.iResolution.y-event.y,
        su.iMouse.z,
        su.iMouse.w
    };
    if (su.isMouseInputClampedToWindow)
    {
        mouse.x = std::max(std::min(mouse.x, su.iResolution.x), 0.f);
        mouse.y = std::max(std::min(mouse.y, su.iResolution.y), 0.f);
    }
    if (su.iMouse == mouse)
        return;
    su.iUserAction = true;
    su.iMouse = mouse;
    su.fragment.uniformBuffer->markUniformForSubmission(su.iUserActionUniform.get());
    su.fragment.uniformBuffer->markUniformForSubmission(su.iMouseUniform.get());
    //su.updateDataRangeII = true;
}

//----------------------------------------------------------------------------//
 
void EventManager::onReceive(vir::Event::MouseButtonReleaseEvent& event)
{
    auto& su = *(app_.sharedUniforms);
    if (!su.isCameraMouseInputEnabled)
        event.handled = true; // Prevent propagation to vir::InputCamera
    if (!su.isMouseInputEnabled)
        return;
    glm::vec4 mouse = 
    {
        su.iMouse.x,
        su.iMouse.y,
        su.iMouse.z*-1,
        su.iMouse.w
    };
    if (su.iMouse == mouse)
        return;
    su.iUserAction = true;
    su.iMouse.z = mouse.z;
    su.fragment.uniformBuffer->markUniformForSubmission(su.iUserActionUniform.get());
    su.fragment.uniformBuffer->markUniformForSubmission(su.iMouseUniform.get());
    //su.updateDataRangeII = true;
}

//----------------------------------------------------------------------------//

void EventManager::onReceive(vir::Event::KeyPressEvent& event)
{
    if 
    (
        event.keyCode == VIR_KEY_ESCAPE &&
        vir::Window::instance()->cursorStatus() == 
            vir::Window::CursorStatus::Captured
    ) // Un-capture mouse on ESC
    {
        app_.setMouseCaptured(false);
    }
    auto stKeyCode = vir::inputKeyCodeVirToShaderToy(event.keyCode);
    // Keys with no ShaderToy key code (e.g., Page Up, Home, or the key next to
    // the left Shift on non-US keyboards) are mapped to -1
    if (stKeyCode < 0 || stKeyCode > 255)
        return;
    auto& su = *(app_.sharedUniforms);
    auto& data(su.iKeyboard[stKeyCode]);
    static auto* inputState = vir::InputState::instance();
    auto& status = inputState->keyState(event.keyCode);
    data.x = (int)status.isPressed();
    data.y = (int)status.isHeld();
    data.z = (int)status.isToggled();
    su.fragment.uniformBuffer->markArrayUniformRangeForSubmission
    (
        su.iKeyboardUniform.get(), 
        stKeyCode
    );
}

//----------------------------------------------------------------------------//

void EventManager::onReceive(vir::Event::KeyReleaseEvent& event)
{
    auto stKeyCode = vir::inputKeyCodeVirToShaderToy(event.keyCode);
    // Keys with no ShaderToy key code (e.g., Page Up, Home, or the key next to
    // the left Shift on non-US keyboards) are mapped to -1
    if (stKeyCode < 0 || stKeyCode > 255)
        return;
    auto& su = *(app_.sharedUniforms);
    auto& data(su.iKeyboard[stKeyCode]);
    static auto* inputState = vir::InputState::instance();
    data.x = 0;
    data.y = 0;
    data.z = (int)inputState->keyState(event.keyCode).isToggled();
    su.fragment.uniformBuffer->markArrayUniformRangeForSubmission
    (
        su.iKeyboardUniform.get(), 
        stKeyCode
    );
}

}