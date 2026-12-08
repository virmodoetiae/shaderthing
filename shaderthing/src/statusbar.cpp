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

#include <algorithm>

#include "thirdparty/imgui/imgui.h"
#include "thirdparty/imgui/misc/cpp/imgui_stdlib.h"

#include "vir/include/vir.h"

#include "shaderthing/include/statusbar.h"

namespace ShaderThing
{

std::vector<StatusBar::Message> StatusBar::messageQueue_ = {};
float                           StatusBar::defaultMessageDuration = 3.0f; // s

//----------------------------------------------------------------------------//

void StatusBar::renderGui(bool withSeparator, float width)
{
    // The separator is always rendered, so that the layout does not change
    // depending on whether there are messages or not
    if (withSeparator)
        ImGui::Separator();
    if (messageQueue_.empty())
        return;

    // The queue is rendered in order, each message is rendered for
    // its specified time duration
    auto& message = messageQueue_[0];
    if (width <= 0.f)
        width = ImGui::GetContentRegionAvail().x;
    const float time = vir::Window::instance()->time()->outerTime();
    if (message.firstShownTime < 0.f)
        message.firstShownTime = time;

    // Messages too long to fit the available width are scrolled through at
    // constant speed, after a short pause
    const char* textBegin = message.text.c_str();
    const char* textEnd = textBegin + message.text.size();
    const float overflow = ImGui::CalcTextSize(textBegin, textEnd).x - width;
    float scrollOffset = 0.f;
    if (overflow > 0.f)
    {
        const float scrollPause = 1.f;                         // s
        const float scrollSpeed = 5.f*ImGui::GetFontSize();    // px/s
        scrollOffset =
            std::min
            (
                std::max
                (
                    (time-message.firstShownTime-scrollPause)*scrollSpeed,
                    0.f
                ),
                overflow
            );
    }
    const bool isEndShown = scrollOffset >= overflow;

    auto position = ImGui::GetCursorScreenPos();
    auto drawList = ImGui::GetWindowDrawList();
    drawList->PushClipRect
    (
        position,
        ImVec2(position.x + width, position.y + ImGui::GetFontSize()),
        true
    );
    drawList->AddText
    (
        ImVec2(position.x - scrollOffset, position.y),
        message.textColorABGR,
        textBegin,
        textEnd
    );
    drawList->PopClipRect();

    // The message is removed (or moved to the end of the queue) after rendering
    // it, once it has been displayed for its duration since its end was first
    // shown
    if (!isEndShown)
        return;
    if (message.endShownTime < 0.f)
        message.endShownTime = time;
    if (time - message.endShownTime <= message.duration)
        return;
    if (!message.isPersistent)
    {
        messageQueue_.erase(messageQueue_.begin());
        return;
    }
    message.duration = StatusBar::defaultMessageDuration;
    message.firstShownTime = -1.f;
    message.endShownTime = -1.f;
    if (messageQueue_.size() > 1) // Move to end of queue
        std::rotate
        (
            messageQueue_.begin(),
            messageQueue_.begin() + 1,
            messageQueue_.end()
        );
}

//----------------------------------------------------------------------------//

float StatusBar::height(bool withSeparator)
{
    // The spacing after the preceding item, the separator (1 px thick) with
    // its own spacing, and the message text
    const float itemSpacing = ImGui::GetStyle().ItemSpacing.y;
    return
        itemSpacing +
        (withSeparator ? 1.f + itemSpacing : 0.f) +
        ImGui::GetFontSize();
}

//----------------------------------------------------------------------------//

void StatusBar::queueMessage
(
    const std::string& text,
    bool isPersistent, 
    float durationInSeconds,
    unsigned int textColorABGR
)
{
    // Only queue the message if it does not exist already
    if
    (
        std::find_if
        (
            messageQueue_.begin(),
            messageQueue_.end(),
            [&text](const Message& message)
            {
                return text == message.text;
            }
        ) == messageQueue_.end()
    )
    {
        // Actually, newly queued messages should be displayed first, so calling
        // this "queueMessage(...)" might be a bit misleading. Oh, well
        messageQueue_.insert
        (
            messageQueue_.begin(), 
            Message{text, isPersistent, durationInSeconds, textColorABGR}
        );
        // If the new message is inserted when the currently displayed message's
        // timer is close to running out, the newly inserted message will be
        // rendered, and the the previously displayed message will only be
        // rendered for its remaining duration, afterwards. If said duration is 
        // very short, the previous message will simply flash very briefly. This
        // is somewhat glitchy to see, so simply reset its timer
        if (messageQueue_.size() > 1)
        {
            messageQueue_[1].duration = StatusBar::defaultMessageDuration;
            // Displayed (and scrolled through) again from the start
            messageQueue_[1].firstShownTime = -1.f;
            messageQueue_[1].endShownTime = -1.f;
        }
    }
}

//----------------------------------------------------------------------------//

void StatusBar::queueMessage
(
    const std::string& text,
    unsigned int textColorABGR
)
{
    queueMessage(text, true, defaultMessageDuration, textColorABGR);
}

//----------------------------------------------------------------------------//

void StatusBar::queueTemporaryMessage
(
    const std::string& text,
    float duration,
    unsigned int textColorABGR
)
{
    queueMessage(text, false, duration, textColorABGR);
}

//----------------------------------------------------------------------------//

void StatusBar::removeMessageFromQueue
(
    const std::string& text
)
{
    auto it = std::find_if
    (
        messageQueue_.begin(),
        messageQueue_.end(),
        [&text](const Message& message)
        {
            return text == message.text;
        }
    );
    if(it != messageQueue_.end())
        messageQueue_.erase(it);
}

//----------------------------------------------------------------------------//

void StatusBar::clearMessageQueue()
{
    messageQueue_.clear();
}

}