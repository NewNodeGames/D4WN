/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* Space is PLAY even when a plugin's panel has the keyboard. On Windows a plugin's editor is a native window of the
 * plugin's own DLL: the key goes straight to it and D4WN never hears it. A message hook on D4WN's own thread sees
 * every key first: a Space meant for a plugin window (made by another module, not a text box) becomes PLAY. */
#include <functional>

#ifdef _WIN32
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>

static std::function<void()> spaceAction;
static HHOOK hook = nullptr;

static bool isTextBox (HWND w)
{
    wchar_t cls[64] {};
    GetClassNameW (w, cls, 63);
    return _wcsicmp (cls, L"Edit") == 0 || _wcsnicmp (cls, L"RichEdit", 8) == 0 || _wcsnicmp (cls, L"RICHEDIT", 8) == 0;
}

static LRESULT CALLBACK getMsg (int code, WPARAM wp, LPARAM lp)
{
    if (code >= 0 && wp == PM_REMOVE)
    {
        auto* m = reinterpret_cast<MSG*> (lp);
        if (m != nullptr && m->message == WM_KEYDOWN && m->wParam == VK_SPACE && (m->lParam & (1 << 30)) == 0
            && m->hwnd != nullptr && ! isTextBox (m->hwnd)
            && (HINSTANCE) GetWindowLongPtrW (m->hwnd, GWLP_HINSTANCE) != GetModuleHandleW (nullptr)
            && (GetKeyState (VK_CONTROL) & 0x8000) == 0 && (GetKeyState (VK_MENU) & 0x8000) == 0)
        {
            m->message = WM_NULL;   /* the plugin does not get it ... */
            if (spaceAction) spaceAction();   /* ... D4WN plays */
        }
        else if (m != nullptr && m->message == WM_KEYUP && m->wParam == VK_SPACE && m->hwnd != nullptr && ! isTextBox (m->hwnd)
                 && (HINSTANCE) GetWindowLongPtrW (m->hwnd, GWLP_HINSTANCE) != GetModuleHandleW (nullptr))
            m->message = WM_NULL;
    }
    return CallNextHookEx (hook, code, wp, lp);
}

void installPluginSpaceHook (std::function<void()> action)
{
    spaceAction = std::move (action);
    if (hook == nullptr) hook = SetWindowsHookExW (WH_GETMESSAGE, getMsg, nullptr, GetCurrentThreadId());
}
void removePluginSpaceHook()
{
    if (hook != nullptr) UnhookWindowsHookEx (hook);
    hook = nullptr;
    spaceAction = nullptr;
}
#else
/* macOS / Linux: the plugin's view lives in D4WN's own window, the keys come through JUCE (PluginWindow, focus) */
void installPluginSpaceHook (std::function<void()>) {}
void removePluginSpaceHook() {}
#endif

#ifdef _WIN32
#include <cstring>
/* where it crashed, as offsets into the modules - readable later with the PDB the build keeps */
#include <string>
#include <cstdio>
std::string windowsCrashReport (void* info)
{
    std::string r;
    char line[600];
    auto where = [&line] (void* addr) -> std::string {
        HMODULE mod = nullptr;
        char name[MAX_PATH] = {};
        if (GetModuleHandleExA (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR) addr, &mod) && mod != nullptr)
        {
            GetModuleFileNameA (mod, name, MAX_PATH);
            const char* base = std::strrchr (name, '\\');
            std::snprintf (line, sizeof (line), "%s+0x%llx", base != nullptr ? base + 1 : name, (unsigned long long) ((char*) addr - (char*) mod));
            return line;
        }
        std::snprintf (line, sizeof (line), "0x%llx", (unsigned long long) addr);
        return line;
    };
    auto* ep = (EXCEPTION_POINTERS*) info;
    if (ep != nullptr && ep->ExceptionRecord != nullptr)
        r += "EXCEPTION 0x" + [&] { char b[32]; std::snprintf (b, sizeof (b), "%lx", (unsigned long) ep->ExceptionRecord->ExceptionCode); return std::string (b); }()
           + " at " + where (ep->ExceptionRecord->ExceptionAddress) + "\n";
    void* frames[64] = {};
    const int n = (int) CaptureStackBackTrace (0, 64, frames, nullptr);
    for (int i = 0; i < n; ++i) r += "  " + std::to_string (i) + ": " + where (frames[i]) + "\n";
    return r;
}
#endif

#ifdef _WIN32
/* the plugin-scan helper: a plugin that crashes there must not pop up Windows' error box */
void quietCrashDialogs() { SetErrorMode (SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX); }
#endif
