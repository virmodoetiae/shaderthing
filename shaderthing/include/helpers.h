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

#include <functional>
#include <string>
#include <vector>

#include "shaderthing/include/typedefs.h"

#include "thirdparty/glm/glm.hpp"
#include "thirdparty/imgui/imgui.h"

struct ImVec4;

namespace ShaderThing
{

// Forwards
struct Layer;

namespace Helpers
{

bool isCtrlKeyPressed(ImGuiKey key);

bool isCtrlShiftKeyPressed(ImGuiKey key);

glm::vec2 normalizedWindowResolution();

unsigned int countNewLines(const std::string& text);

unsigned int findSmallestFreeLayerId(const UPtrVector<Layer>& layers);

std::string fileExtension(const std::string& filepath, bool toLowerCase=true);

std::string filename(const std::string& filepath);

void splitFilepath
(
    const std::string& filepath, 
    std::string& filepathNoExtension, 
    std::string& fileExtension
);

std::string appendToFilename(const std::string& filepath, const std::string& s);

std::string randomString(const unsigned int size);

std::vector<unsigned char> readFile(const std::string& filepath);

bool writeFile
(
    const std::string& filepath,
    const std::vector<unsigned char>& data
);

std::string format(float value, unsigned int precision);

const char* autoRescaleMemoryValue(double& value);

void renderTextureMemoryEstimateGui
(
    uint64_t textureSize,
    InternalFormat internalFormat,
    bool is2D
);

void oneLineColorfulText
(
    const std::string& text, 
    const std::vector<std::pair<char, ImVec4>>& colors = {}
);

// To be called from within a popup (e.g., right after a successful
// ImGui::BeginPopupModal): dims the window from which the popup was opened
// (i.e., the first non-child, non-popup ancestor of the popup, including its
// title/menu bars, or its whole dock node if docked), drawing behind the popup
// itself. Meant as a replacement for ImGui's own modal dimming, which is
// disabled (see App::initialize) as it is applied to all viewports, including
// the main window, where it accumulates frame after frame when tiled rendering
// is enabled (the main window buffer is only swapped once all tiles have been
// rendered, while the GUI is drawn into it every frame)
void dimPopupParentWindow(const ImVec4& color = ImVec4(.8f, .8f, .8f, .35f));

// As ImGui::Image, but with the texture sampled according to its own
// filtering settings, as the ImGui renderer backend otherwise overrides them
// with its own (linear filtering, no mipmaps) since ImGui 1.92.8
void imageWithOwnSampling
(
    ImTextureID id,
    const ImVec2& size,
    const ImVec2& uv0 = ImVec2(0, 0),
    const ImVec2& uv1 = ImVec2(1, 1)
);

//float parseComputeArrayExpression(const std::string& expression, float* array);

// Get the format string of a numeric value type such that:
// 1) if value < lowExpThreshold or value > highExpThreshold, the format will
//    consists of expDigits digits in exponential notation;
// 2) otherwise, the format will consist of floatDigits digits in regular
//    floating point notation
template<typename T>
std::string getFormat
(
    const T& value, 
    float lowExpThreshold=1e-3, 
    float highExpThreshold=1e3,
    unsigned int floatDigits=3,
    unsigned int expDigits=2
);

// Appends the smallest index from 2 up to name, as " (2)" (or as "_2" if
// disallowSpaces, in which case spaces are also replaced with underscores),
// for which isNameInUse(name) is false. An empty name is replaced with a
// random one first
void enforceUniqueName
(
    std::string& name,
    const std::function<bool(const std::string&)>& isNameInUse,
    bool disallowSpaces=false
);

// As above, with the name in use if it is that of any of the items other
// than skipItem
template<typename T>
void enforceUniqueName
(
    std::string& name, 
    const UPtrVector<T>& items, 
    const T* skipItem=nullptr,
    bool disallowSpaces=false
)
{
    enforceUniqueName
    (
        name,
        [&items, skipItem](const std::string& candidate)
        {
            for (const UPtr<T>& item : items)
            {
                if (item.get() != skipItem && item->name() == candidate)
                    return true;
            }
            return false;
        },
        disallowSpaces
    );
}

}

}