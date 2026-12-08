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
#include <future>
#include <thread>
#include <vector>

namespace pfd
{
enum class opt : uint8_t;
}

namespace ShaderThing
{

// Non-blocking wrapper around portable-file-dialogs (pfd). There is a single
// instance, so at most one dialog is open at any time. Each dialog runs in a
// separate thread, which only creates the pfd dialog and waits for its result
// (on Windows, pfd pumps messages while waiting, which is harmless there, as
// that thread owns no windows). All other state (isOpen_, selection_, the
// future and the thread itself) is only accessed from the main thread, the
// result being collected by polling isOpen(). While a dialog is open, the app
// blocks its GUI with a modal popup (see App::renderFileDialogPopupGui), so
// that nothing the dialog's deferred action depends on can change meanwhile.
// In version 1.x, rare crashes with this non-blocking approach led to the use
// of blocking dialogs instead: their cause was never identified, but a lost
// wake-up race in pfd's executor::start_func (fixed since) and multiple
// independently polled instances were then in play
class FileDialog
{
private:
    enum class Type
    {
        OpenFile,
        SaveFile
    };
    bool                                  isOpen_       = false;
    void*                               nativeDialog_ = nullptr;
    std::vector<std::string>              selection_;
    std::future<std::vector<std::string>> futureSelection_;
    std::thread                           thread_;
    auto dialogTask
    (
              Type                      type,
        const std::string&              title,
        const std::vector<std::string>& filters,
        const std::string&              defaultPath,
        const pfd::opt                  opt
    );
    FileDialog() = default;
public:
    // Single instance, so that at most one file dialog is open at any time.
    // Dialogs are non-blocking (i.e., run in a separate thread), so the app
    // keeps running while a dialog is open
    static FileDialog& instance();
    FileDialog(const FileDialog&) = delete;
    FileDialog& operator=(const FileDialog&) = delete;
    ~FileDialog();
    // Both run functions return false (and do nothing) if a dialog is already
    // open. Actions depending on the dialog's selection should be deferred
    // until isOpen() returns false, and should then check hasSelection(), as
    // the dialog might have been cancelled
    bool runOpenFileDialog
    (
        const std::string&              title = "Open file",
        const std::vector<std::string>& filters = {"All files", "*"},
        const std::string&              defaultPath = ".",
        const bool                      multipleSelection = false
    );
    bool runSaveFileDialog
    (
        const std::string&              title = "Save file",
        const std::vector<std::string>& filters = {"All files", "*"},
        const std::string&              defaultPath = "."
    );
    // Polls the result of the dialog. Returns false once the dialog has been
    // closed, whether a selection was made or not
    bool isOpen();
    bool hasSelection() const {return !selection_.empty();}
    void clearSelection() {selection_.clear();}
    const std::vector<std::string>& selection() const {return selection_;}
};
    
}