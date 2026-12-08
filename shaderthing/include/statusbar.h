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
#include <vector>

namespace ShaderThing
{

class StatusBar
{
private :
    struct Message
    {
        std::string  text;
        bool         isPersistent;
        float        duration = 1.f;
        // Two digits per channel (0-256 in hex, i.e., 00-ff), per 4 channels, 
        // namely transparency (alpha), blue, green, red, in that order
        unsigned int textColorABGR = 0xff00ffff; // Yellow
        // Times (s, window time) at which the message was first displayed and
        // at which its end was first displayed (later, for messages scrolled
        // through as too long to fit the available width), negative if not
        // yet. Timestamps are used instead of accumulating frame time steps,
        // as the time step of the first frame after a blocking operation
        // (e.g., a blocking file dialog) can be arbitrarily long
        float        firstShownTime = -1.f;
        float        endShownTime   = -1.f;
    };
    static std::vector<Message> messageQueue_;
    // Prevent any type of instantiation (the class itself only serves as a 
    // private namespace)
    StatusBar() = delete;
    StatusBar(const StatusBar&) = delete;
    StatusBar(StatusBar&&) = delete;
    StatusBar(int value) = delete;
    StatusBar& operator=(const StatusBar&) = delete;
    StatusBar& operator=(StatusBar&&) = delete;
    // Helpers
    static void queueMessage
    (
        const std::string& text,
        bool isPersistent, 
        float durationInSeconds,
        unsigned int textColorABGR
    );
public:
    static float defaultMessageDuration;
    // Renders the current message, if any, at the cursor position, within the
    // provided width (if <= 0, the whole available width). Messages that do
    // not fit are scrolled through, and their display duration only starts
    // counting down once their end is shown. The cursor is not advanced past
    // the message, so the caller must leave room for it (see height())
    static void renderGui(bool withSeparator = true, float width = 0.f);
    // Height occupied by the status bar (with its separator) when rendered
    // after another item
    static float height(bool withSeparator = true);
    static void queueMessage
    (
        const std::string& text, 
        unsigned int textColorABGR = 0xff00ffff
    );
    static void queueTemporaryMessage
    (
        const std::string& text, 
        float durationInSeconds = defaultMessageDuration,
        unsigned int textColorABGR = 0xff00ffff
    );
    static void removeMessageFromQueue(const std::string& text);
    static void clearMessageQueue();
};

}