#pragma once
#include <windows.h>
#include <cstdint>

// Published via FH3ModApi::get_interface("FH3ModPlatform.InputCapture", 1).
// State pointers have the Windows XINPUT_STATE ABI. read_state includes platform
// translation but bypasses menu capture, so the owner can still navigate its UI.
// Capture runs only for intended platform/mod callers and the virtual WGI pad;
// unrelated native callers are untouched. Native peripheral priority bypasses
// translation and capture and neutralizes the virtual pad, including owner reads.
// Callback must not reenter this interface or throw.
// unregister_capture waits for any callback to finish; call it before unloading.
struct FH3InputCapture {
    uint32_t size;
    DWORD (WINAPI* read_state)(DWORD index, void* state);
    int (*register_capture)(void* owner, void (*callback)(void*, DWORD, void*));
    void (*unregister_capture)(void* owner);
};
