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
#include <cctype>
#include <charconv>
#include <ctime>

#include "thirdparty/imgui/imgui.h"
#include "thirdparty/imgui/imgui_internal.h"

#include "vir/include/vir.h"

#include "shaderthing/include/helpers.h"
#include "shaderthing/include/layer.h"

namespace ShaderThing
{

namespace Helpers
{

//----------------------------------------------------------------------------//

bool isCtrlKeyPressed(ImGuiKey key)
{
    return
    (
        ImGui::IsKeyDown(ImGuiKey_LeftCtrl) &&
        ImGui::IsKeyPressed(key, false)
    );
}

//----------------------------------------------------------------------------//

bool isCtrlShiftKeyPressed(ImGuiKey key)
{
    return
    (
        ImGui::IsKeyDown(ImGuiKey_LeftCtrl) &&
        ImGui::IsKeyDown(ImGuiKey_LeftShift) &&
        ImGui::IsKeyPressed(key, false)
    );
}

//----------------------------------------------------------------------------//

glm::vec2 normalizedWindowResolution()
{
    static const auto* window(vir::Window::instance());
    float windowAspectRatio = window->iconified() ? 1.f : window->aspectRatio();
    return
    {
        windowAspectRatio > 1.f ? 1.f : windowAspectRatio,
        windowAspectRatio < 1.f ? 1.0 : 1.0/windowAspectRatio
    };
}

//----------------------------------------------------------------------------//

unsigned int countNewLines(const std::string& text)
{
    unsigned int result(0);
    for (auto c : text)
        result += (unsigned int)(c == '\n');
    return result;
}

//----------------------------------------------------------------------------//

unsigned int findSmallestFreeLayerId(const UPtrVector<Layer>& layers)
{
    std::vector<unsigned int> ids(layers.size());
    unsigned int id(0);
    for (auto& layer : layers)
    {
        ids[id++] = layer->id;
    }
    std::sort(ids.begin(), ids.end());
    for (id=0; id<layers.size(); id++)
    {
        if (id < ids[id])
            return id;
    }
    return id;
}

//----------------------------------------------------------------------------//

std::string fileExtension(const std::string& filepath, bool toLowerCase)
{
    std::string fileExtension = "";
    bool foundDot(false);
    for (int i=(int)filepath.size()-1; i>=0; i--)
    {
        const char& c(filepath[i]);
        if (c == '\\' || c == '/')
            break;
        if (!foundDot)
        {
            foundDot = (c == '.');
            fileExtension = c + fileExtension;
        }
        else break;
    }
    if (toLowerCase)
        std::transform
        (
            fileExtension.begin(), 
            fileExtension.end(), 
            fileExtension.begin(), 
            ::tolower
        );
    return foundDot ? fileExtension : "";
}

//----------------------------------------------------------------------------//

std::string filename(const std::string& filepath)
{
    std::string filename = "";
    bool foundSlash(false);
    for (int i=(int)filepath.size()-1; i>=0; i--)
    {
        const char& c(filepath[i]);
        foundSlash = (c == '\\' || c == '/');
        if (!foundSlash)
            filename = c + filename;
        else break;
    }
    return foundSlash ? filename : "";
}

//----------------------------------------------------------------------------//

void splitFilepath
(
    const std::string& filepath,
    std::string& filepathNoExtension,
    std::string& fileExtension
)
{
    filepathNoExtension.clear();
    fileExtension.clear();
    bool foundDot(false);
    int i = 0;
    for (i=(int)filepath.size()-1; i>=0; i--)
    {
        const char& c(filepath[i]);
        if (c == '\\' || c == '/')
            break;
        if (!foundDot)
        {
            foundDot = (c == '.');
            fileExtension = c + fileExtension;
        }
        else break;
    }
    if (foundDot)
        filepathNoExtension = filepath.substr(0, i+1);
    else
        filepathNoExtension = filepath;
}

//----------------------------------------------------------------------------//

std::string appendToFilename(const std::string& filepath, const std::string& s)
{
    std::string filepathNoExtension;
    std::string fileExtension;
    splitFilepath(filepath, filepathNoExtension, fileExtension);
    return filepathNoExtension+s+fileExtension;
}

//----------------------------------------------------------------------------//

std::string randomString(const unsigned int size)
{
    srand((unsigned)time(NULL));
    static const char alphanum[] =
        "0123456789"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz";
    auto tmp = std::string();
    tmp.reserve(size);
    for (unsigned int i = 0; i < size; ++i)
        tmp += alphanum[rand() % (sizeof(alphanum) - 1)];
    return tmp;
}

//----------------------------------------------------------------------------//

void enforceUniqueName
(
    std::string& name,
    const std::function<bool(const std::string&)>& isNameInUse,
    bool disallowSpaces
)
{
    if (name == "")
        name = Helpers::randomString(6);
    if (disallowSpaces)
        std::replace(name.begin(), name.end(), ' ', '_');
    const std::string name0(name);
    int index = 2;
    while (isNameInUse(name))
    {
        if (disallowSpaces)
            name = name0 + "_" + std::to_string(index);
        else
            name = name0 + " (" + std::to_string(index) + ")";
        ++index;
    }
}

//----------------------------------------------------------------------------//

std::vector<unsigned char> readFile(const std::string& filepath)
{
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file)
        return {};
    std::streamoff size = file.tellg();
    if (size <= 0 || uint64_t(size) > UINT32_MAX) // Fail if size > UINT32_MAX
        return {};
    std::vector<unsigned char> fileData;
    fileData.resize(size_t(size));
    file.seekg(0, std::ios::beg);
    if (!file.read(reinterpret_cast<char*>(fileData.data()), size))
        return {};
    return fileData; // NRVO — no copy, no move
}

//----------------------------------------------------------------------------//

bool writeFile
(
    const std::string& filepath, 
    const std::vector<unsigned char>& data
)
{
    if (data.size() > UINT32_MAX) // Fail if size > UINT32_MAX
        return false;
    std::ofstream file(filepath, std::ios::binary | std::ios::trunc);
    if (!file)
        return false;
    file.write(reinterpret_cast<const char*>(data.data()),
               static_cast<std::streamsize>(data.size()));
    return static_cast<bool>(file);
}

//----------------------------------------------------------------------------//

const char* autoRescaleMemoryValue(double& value)
{
    int k = 0;
    while (value >= 1024)
    {
        value /= 1024;
        k++;
    }
    static std::map<int, const char*> uom = 
    {
        {0, "byte(s)"},
        {1, "KiB"}, 
        {2, "MiB"}, 
        {3, "GiB"}, 
        {4, "TiB"},
        {5, "PiB"},
        {6, "EiB"},
        {7, "ZiB"}
    };
    return uom.at(k);
}

//----------------------------------------------------------------------------//

std::string format(float value, unsigned int precision) 
{
    char buffer[8]; 
    int out = std::snprintf(buffer, sizeof(buffer), "%.*f", precision, value);
    if (out > 0 && (size_t)out < sizeof(buffer))
        return std::string(buffer);
    return "";
}

//----------------------------------------------------------------------------//

void dimPopupParentWindow(const ImVec4& color)
{
    ImGuiWindow* popup = ImGui::GetCurrentWindow();
    if (popup == nullptr || !(popup->Flags & ImGuiWindowFlags_Popup))
        return;
    ImGuiWindow* target = popup->ParentWindow;
    while
    (
        target != nullptr &&
        (
            target->Flags & 
            (ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_Popup)
        )
    )
        target = target->ParentWindow;
    if (target == nullptr)
        return;
    const ImRect rect = 
        target->DockIsActive && target->DockNode != nullptr ?
        target->DockNode->Rect() : 
        target->Rect();
    // Same fade-in as ImGui's own modal dimming: GImGui->DimBgRatio is still
    // updated by ImGui every frame (from 0 to 1 in ~1/6 s while a modal is
    // open), regardless of the ImGuiCol_ModalWindowDimBg alpha being zero
    const ImU32 col = ImGui::GetColorU32
    (
        ImVec4(color.x, color.y, color.z, color.w*GImGui->DimBgRatio)
    );
    if ((col & IM_COL32_A_MASK) == 0)
        return;

    // If the popup is not in the same viewport (i.e., platform window) as the
    // target window, the latter can simply be dimmed via the foreground draw
    // list of its own viewport, as the popup is not there to be covered
    if (popup->Viewport != target->Viewport)
    {
        ImDrawList* drawList = ImGui::GetForegroundDrawList(target->Viewport);
        drawList->PushClipRect(rect.Min, rect.Max, false);
        drawList->AddRectFilled(rect.Min, rect.Max, col);
        drawList->PopClipRect();
        return;
    }

    // Otherwise, same approach as ImGui's own
    // RenderDimmedBackgroundBehindWindow: the dimming rectangle is drawn on the
    // popup's own draw list, in a draw command of its own, which is then moved
    // to the front of the draw list, so that it is rendered before (i.e.,
    // behind) the popup background and contents, but after (i.e., on top of)
    // the target window and all of its child windows
    ImDrawList* drawList = popup->DrawList;
    if (drawList->CmdBuffer.Size == 0)
        drawList->AddDrawCmd();
    drawList->PushClipRect(rect.Min, rect.Max, false);
    // PushClipRect does not guarantee a new draw command: if the last command
    // is empty (as it is right after Begin) and the previous one has the same
    // clip rect (e.g., the popup's decorations, clipped to the viewport rect,
    // which coincides with the target window rect when the latter fills its
    // own platform window), the two are merged and the dimming rectangle would
    // be appended to the popup's decorations. Hence, a new command is forced
    if (drawList->CmdBuffer.back().ElemCount != 0)
        drawList->AddDrawCmd();
    // Legacy stroke, as otherwise, since ImGui 1.93, a rect with non-integer
    // coordinates is drawn anti-aliased, with more than the 6 indices below
    drawList->AddRectFilled
    (
        rect.Min,
        rect.Max,
        col,
        0.f,
        ImDrawFlags_StrokeLegacy
    );
    ImDrawCmd cmd = drawList->CmdBuffer.back();
    IM_ASSERT(cmd.ElemCount == 6);
    drawList->CmdBuffer.pop_back();
    drawList->CmdBuffer.push_front(cmd);
    // A new command is needed, as CmdBuffer.back().IdxOffset would not be
    // correct if any further primitives were appended to the same command
    drawList->AddDrawCmd();
    drawList->PopClipRect();
}

//----------------------------------------------------------------------------//

void imageWithOwnSampling
(
    ImTextureID id,
    const ImVec2& size,
    const ImVec2& uv0,
    const ImVec2& uv1
)
{
    const ImGuiPlatformIO& platformIO = ImGui::GetPlatformIO();
    // Only provided by some renderer backends (e.g., OpenGL)
    bool ownSampling = platformIO.DrawCallback_SetSamplerFromTex != nullptr;
    // The callbacks are added to the draw list of the current window, i.e.,
    // that of the image
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (ownSampling)
        drawList->AddCallback
        (
            platformIO.DrawCallback_SetSamplerFromTex,
            nullptr
        );
    ImGui::Image(id, size, uv0, uv1);
    if (ownSampling)
        drawList->AddCallback
        (
            platformIO.DrawCallback_ResetRenderState,
            nullptr
        );
}

//----------------------------------------------------------------------------//

// This approach is a modification of mine to the one proposed here
// https://github.com/ocornut/imgui/issues/902#issuecomment-1103072284, which
// did not result in pixel-perfect alignment with other lines rendered with the
// traditional ImGui::Text(). This approach fixes this, but it is currently
// limited to one-line-only-text (not meant to be used with multi-line static
// text). I suspect It wouldn't be too difficult to extend, I simply don't
// need it for now
void oneLineColorfulText
(
    const std::string& text, 
    const std::vector<std::pair<char, ImVec4>>& colors
)
{
    auto p = ImGui::GetCursorScreenPos();
    auto im_colors = ImGui::GetStyle().Colors;
    const auto default_color = im_colors[ImGuiCol_Text];
    std::string temp_str;
    struct text_t 
    {
        ImVec4 color;
        std::string text;
    };
    std::vector<text_t> texts;
    bool color_time = false;
    ImVec4 last_color = default_color;
    int nControlChars(0);
    for (const auto& i : text) 
    {
        if (color_time) 
        {
            const auto& f = std::find_if
            (
                colors.begin(), 
                colors.end(), 
                [i](const auto& v) {return v.first == i;}
            );
            if (f != colors.end())
                last_color = f->second;
            else
                temp_str += i;
            color_time = false;
            continue;
        };
        switch (i) 
        {
        case '$':
            ++nControlChars;
            color_time = true;
            if (!temp_str.empty()) 
            {
                texts.push_back({last_color, temp_str});
                temp_str.clear();
            };
            break;
        default:
            temp_str += i;
        };
    };
    if (!temp_str.empty()) 
    {
        texts.push_back({ last_color, temp_str });
        temp_str.clear();
    };
    int nChars = text.size()-2*nControlChars;
    auto dummy = std::string(nChars, ' ');
    ImGui::Text(dummy.c_str());
    float dx = ImGui::CalcTextSize(dummy.c_str()).x/nChars;
    float x = p.x;
    for (int i=0; i<(int)texts.size(); i++)
    {
        auto& texti = texts[i];
        im_colors[ImGuiCol_Text] = texti.color;
        ImGui::RenderText(ImVec2(x, p.y), texti.text.c_str());
        x += texti.text.size()*dx;
    }
    im_colors[ImGuiCol_Text] = default_color;
}

//----------------------------------------------------------------------------//

void renderTextureMemoryEstimateGui
(
    uint64_t textureSize,
    InternalFormat internalFormat,
    bool is2D
)
{
    double requiredMemory = textureSize;
    double memoryPerPixel = 
        vir::TextureBuffer::internalFormatToBytes.at(internalFormat);
    requiredMemory *= memoryPerPixel;
    // Show a warning for good measure when creating beefier textures,
    // threshold arbitrarily set at 64 MiB of VRAM
    if (requiredMemory >= 67108864)
    {
        // Mip maps occupy a theoretical maximum of an additional 
        // 1/8 + 1/64 + 1/512 + 1/4096 + 1/... = 1/7 of the memory
        // occupied by the base level of a 3D texture, while for
        // 2D textures this is 1/4 + 1/16 + 1/64 + ... = 1/3 of the
        // memory occupied by the base level
        double mipmapsMemory = 
            std::floor(requiredMemory/memoryPerPixel/(is2D?3:7))*memoryPerPixel;
        auto uom1 = Helpers::autoRescaleMemoryValue(requiredMemory);
        auto uom2 = Helpers::autoRescaleMemoryValue(mipmapsMemory);
        ImGui::PushStyleColor(ImGuiCol_Text, {1.f,1.f,0.f,1.f});
        ImGui::Text(
R"(This texture will occupy at least 
%.1f %s of free VRAM, and up to 
an additional %.1f %s for mipmaps. 
Please, make sure your system has 
at least the reported amount of 
free VRAM to avoid program and/or 
system crashes)",
            requiredMemory, 
            uom1,
            mipmapsMemory, 
            uom2
        );
        ImGui::PopStyleColor();
    }
}

//----------------------------------------------------------------------------//

#define RETURN_SCALAR_FORMAT                                            \
    if (value == 0)                                                     \
        return "%.1e";                                                  \
    floatDigits = floatDigits > 9 ? 9 : floatDigits;                    \
    expDigits = expDigits > 9 ? 9 : expDigits;                          \
    std::string format = "%.";                                          \
    if (abs(value) < lowExpThreshold || abs(value) > highExpThreshold)  \
        format += std::to_string(expDigits)+"e";                        \
    else                                                                \
        format += std::to_string(floatDigits)+"f";                      \
    return format;

#define RETURN_VECTOR_FORMAT(nCmpts)                                    \
    if (length(value) == 0)                                             \
        return "%.1e";                                                  \
    floatDigits = floatDigits > 9 ? 9 : floatDigits;                    \
    expDigits = expDigits > 9 ? 9 : expDigits;                          \
    std::string format = "%.";                                          \
    for (int i=0; i<nCmpts; i++)                                        \
    {                                                                   \
        float vi(std::abs(value[i]));                                   \
        if (vi >= lowExpThreshold && vi <= highExpThreshold)            \
            continue;                                                   \
        format += std::to_string(expDigits)+"e";                        \
        return format;                                                  \
    }                                                                   \
    format += std::to_string(floatDigits)+"f";                          \
    return format;

#define TYPED_GET_FORMAT_FUNC(type)                                     \
    template<>                                                          \
    std::string Helpers::getFormat                                      \
    (                                                                   \
        const type& value,                                              \
        float lowExpThreshold,                                          \
        float highExpThreshold,                                         \
        unsigned int floatDigits,                                       \
        unsigned int expDigits                                          \
    )

//----------------------------------------------------------------------------//

TYPED_GET_FORMAT_FUNC(unsigned int){return "%.0f";}

TYPED_GET_FORMAT_FUNC(int){return "%.0f";}

TYPED_GET_FORMAT_FUNC(float){RETURN_SCALAR_FORMAT}

TYPED_GET_FORMAT_FUNC(double){RETURN_SCALAR_FORMAT}

TYPED_GET_FORMAT_FUNC(glm::vec2){RETURN_VECTOR_FORMAT(2)}

TYPED_GET_FORMAT_FUNC(glm::vec3){RETURN_VECTOR_FORMAT(3)}

TYPED_GET_FORMAT_FUNC(glm::vec4){RETURN_VECTOR_FORMAT(4)}

}

}