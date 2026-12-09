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

#include <chrono>

#include "thirdparty/imgui/imgui.h"
#include "thirdparty/portable-file-dialogs/pfd.h"

#include "shaderthing/include/filedialog.h"
#include "shaderthing/include/helpers.h"

namespace ShaderThing
{

FileDialog& FileDialog::instance()
{
    static FileDialog instance;
    return instance;
}

//----------------------------------------------------------------------------//

FileDialog::~FileDialog()
{
    if (!thread_.joinable())
        return;
    // A dialog still open on program exit cannot be closed programmatically
    // (pfd's kill() does not work for file dialogs), and joining its thread
    // would keep the process alive until the user closes the dialog. Hence, the
    // thread is detached, and the dialog is terminated together with the
    // process
    if
    (
        isOpen_ &&
        futureSelection_.wait_for(std::chrono::nanoseconds(0)) !=
        std::future_status::ready
    )
        thread_.detach();
    else
        thread_.join();
}

//----------------------------------------------------------------------------//

auto FileDialog::dialogTask
(
    Type type,
    const std::string& title,
    const std::vector<std::string>& filters, 
    const std::string& defaultPath,
    const pfd::opt opt
)
{
    void** nativeDialogPtr = &nativeDialog_;
    return std::packaged_task<std::vector<std::string>()>
    (
        [nativeDialogPtr, type, title, filters, defaultPath, opt]
        {
#define START_DIALOG_ASYNC(type)                                            \
    (*nativeDialogPtr) = (void*)new type(title, defaultPath, filters, opt); \
    auto dialog = (type*)(*nativeDialogPtr);
            std::vector<std::string> selection;
            if (type == Type::OpenFile)
            {
                START_DIALOG_ASYNC(pfd::open_file)
                while (true)
                {
                    if (!dialog->ready(1000)) // Check every 1000 ms
                        continue;
                    selection = dialog->result();
                    break;
                }
                delete dialog;
            }
            else // if type == Type::SaveFile
            {
                START_DIALOG_ASYNC(pfd::save_file)
                while (true)
                {
                    if (!dialog->ready(1000)) // Check every 1000 ms
                        continue;
                    auto result = dialog->result();
                    if (result.size() > 0)
                    {
                        // Auto try add file extension if not present in 
                        // selection
                        auto fileExtension = Helpers::fileExtension(result);
                        if (fileExtension.size() < 2 && filters.size() > 1)
                        {
                            fileExtension = Helpers::fileExtension
                            (
                                filters.at(1)
                            );
                            if (fileExtension.size() > 1)
                                result += fileExtension;
                        }
                        selection.emplace_back(result);
                    }
                    break;
                }
                delete dialog;
            }
            (*nativeDialogPtr) = nullptr;
            return selection;
        }
    );
}

//----------------------------------------------------------------------------//

bool FileDialog::runOpenFileDialog
(
    const std::string& title,
    const std::vector<std::string>& filters,
    const std::string& defaultPath,
    const bool multipleSelection
)
{
    if (isBusy())
        return false;
    selection_.clear();
    auto opt = multipleSelection ? pfd::opt::multiselect : pfd::opt::none;
    isOpen_ = true;
    type_ = Type::OpenFile;
    auto task = dialogTask(Type::OpenFile, title, filters, defaultPath, opt);
    futureSelection_ = task.get_future();
    thread_ = std::thread(std::move(task));
    return true;
}

//----------------------------------------------------------------------------//

bool FileDialog::runSaveFileDialog
(
    const std::string& title,
    const std::vector<std::string>& filters,
    const std::string& defaultPath
)
{
    if (isBusy())
        return false;
    selection_.clear();
    auto opt = pfd::opt::none;
    isOpen_ = true;
    type_ = Type::SaveFile;
    auto task = dialogTask(Type::SaveFile, title, filters, defaultPath, opt);
    futureSelection_ = task.get_future();
    thread_ = std::thread(std::move(task));
    return true;
}

//----------------------------------------------------------------------------//

bool FileDialog::isOpen()
{
    if (!isOpen_)
        return false;
    auto status = futureSelection_.wait_for(std::chrono::nanoseconds(0));
    if (status != std::future_status::ready)
        return true;
    isOpen_ = false;
    closedFrame_ = ImGui::GetFrameCount();
    if (thread_.joinable())
        thread_.join();
    if (futureSelection_.valid())
    {
        try
        {
            selection_ = futureSelection_.get();
        }
        catch(const std::exception& e)
        {
            std::cerr
                << "ShaderThing::FileDialog::isOpen(): "
                << e.what() << std::endl;
            selection_.clear();
        }
    }
    return false;
}

//----------------------------------------------------------------------------//

bool FileDialog::isDone()
{
    if (isOpen())
        return false;
    return selection_.empty() || ImGui::GetFrameCount() > closedFrame_;
}

//----------------------------------------------------------------------------//

bool FileDialog::isBusy()
{
    if (isOpen())
        return true;
    // The actions on the result are executed in the frame in which the dialog
    // was closed if no selection was made, or in the frame after otherwise
    // (see isDone)
    return ImGui::GetFrameCount() <= closedFrame_ + (selection_.empty() ? 0 : 1);
}

//----------------------------------------------------------------------------//

bool FileDialog::isProcessingSelection()
{
    if (isOpen())
        return false;
    return !selection_.empty() && ImGui::GetFrameCount() <= closedFrame_ + 1;
}

}
