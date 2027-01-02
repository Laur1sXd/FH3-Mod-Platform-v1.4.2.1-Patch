#include "input_devices.hpp"
#include <cstdio>
#include <cstdlib>

using namespace fh3platform::input_devices;

void check(bool b, const char* message) {
    if (!b) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}

struct Obj { void** vt; int refs = 1; bool qi_ok = true; Obj* controller = nullptr; };
struct Factory { void** vt; Obj* result = nullptr; HRESULT hr = S_OK; int calls = 0; Obj* expected = nullptr; };
ULONG WINAPI addref(void* p) { return ++static_cast<Obj*>(p)->refs; }
ULONG WINAPI drop(void* p) { return --static_cast<Obj*>(p)->refs; }
HRESULT WINAPI qi(void* p, REFIID iid, void** out) {
    auto& o = *static_cast<Obj*>(p);
    *out = nullptr;
    check(IsEqualGUID(iid, controller_iid), "query IGameController IID");
    if (!o.qi_ok) return E_NOINTERFACE;
    *out = o.controller;
    addref(*out);
    return S_OK;
}
HRESULT WINAPI convert(void* p, void* controller, void** out) {
    auto& f = *static_cast<Factory*>(p);
    ++f.calls;
    check(controller == f.expected, "FromGameController gets queried interface, not raw pointer");
    *out = f.result;
    if (*out) addref(*out);
    return f.hr;
}

int main() {
    void* obj_vt[] = {reinterpret_cast<void*>(&qi), reinterpret_cast<void*>(&addref), reinterpret_cast<void*>(&drop)};
    void* factory_vt[] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, reinterpret_cast<void*>(&convert)};
    Obj controller{obj_vt}, raw{obj_vt}, typed{obj_vt};
    raw.controller = &controller;
    Factory wheel{factory_vt}, gamepad{factory_vt};
    wheel.expected = gamepad.expected = &controller;

    wheel.result = &typed;
    gamepad.result = &typed;
    check(!eligible(&raw, &wheel, &gamepad, 0x046d, 0xc29b), "wheel rejected even when also convertible to gamepad");
    check(gamepad.calls == 0, "wheel never reaches gamepad conversion");
    check(!eligible(&raw, &wheel, &gamepad, 0x054c, 0x0ce6), "wheel classification wins over known VID/PID");
    wheel.result = nullptr;
    check(eligible(&raw, &wheel, &gamepad, 0x1234, 0x5678), "typed generic gamepad preserved");
    gamepad.result = nullptr;
    check(!eligible(&raw, &wheel, &gamepad, 0x046d, 0xc29b), "unclassified wheel not guessed from axes or buttons");
    check(!eligible(&raw, &wheel, &gamepad, 0x1234, 0x5678), "pedals/shifter/unknown raw device excluded");
    check(!eligible(&raw, &wheel, &gamepad, 0x054c, 0xffff), "Sony vendor alone is insufficient");
    check(eligible(&raw, &wheel, &gamepad, 0x054c, 0x05c4), "DualShock 4 preserved without WGI Gamepad support");
    check(!eligible(&raw, nullptr, nullptr, 0x054c, 0x0df2), "even known IDs wait for reliable wheel exclusion");
    check(!eligible(&raw, nullptr, nullptr, 0x1234, 0x5678), "unavailable APIs fail closed for unknown devices");
    gamepad.result = &typed;
    check(!eligible(&raw, nullptr, &gamepad, 0x046d, 0xc29b), "missing wheel API beats positive gamepad identity");
    wheel.hr = E_FAIL;
    check(!eligible(&raw, &wheel, &gamepad, 0x046d, 0xc29b), "failed wheel query beats positive gamepad identity");
    check(!eligible(&raw, &wheel, &gamepad, 0x054c, 0x0ce6), "failed wheel query cannot be bypassed by Sony ID");
    wheel.hr = S_OK;
    gamepad.hr = E_FAIL;
    gamepad.result = &typed;
    check(!eligible(&raw, &wheel, &gamepad, 0x1234, 0x5678), "failed conversion is not a gamepad");
    raw.qi_ok = false;
    check(!eligible(&raw, &wheel, &gamepad, 0x1234, 0x5678), "failed QueryInterface leaves unknown device native");
    check(controller.refs == 1 && typed.refs == 1, "queried and converted interfaces released on all paths");

    for (unsigned bits = 0; bits < 32; ++bits) {
        const bool real = bits & 1, raw_pad = bits & 2, hid_pad = bits & 4, keyboard = bits & 8, native = bits & 16;
        check(virtual_pad_wanted(native, real, raw_pad, hid_pad, keyboard) ==
            (!native && ((!real && (raw_pad || hid_pad)) || keyboard)), "virtual pad policy truth table");
    }
    bool connected = false;
    int calls = 0;
    auto failure = [&](bool) { ++calls; return E_FAIL; };
    auto success = [&](bool) { ++calls; return S_OK; };
    check(!transition(true, connected, failure) && !connected, "failed add does not mark connected");
    check(transition(true, connected, success) && connected, "failed add can retry");
    const int before = calls;
    check(transition(true, connected, failure) && calls == before, "stable connection needs no callback");
    check(!transition(false, connected, failure) && connected, "failed removal retains connected state");
    check(transition(false, connected, success) && !connected, "failed removal can retry");

    const std::wstring root = L"c:\\azimuth\\", mods = root + L"fh3-mods\\";
    check(translated_caller(mods + L"nitro.dll", mods, root), "platform mod receives translation");
    check(translated_caller(root + L"azimuth-tls.dll", mods, root), "Extra Options bridge preserved");
    check(!translated_caller(root + L"fh2wheel.dll", mods, root), "root wheel DLL sees native XInput");
    check(!translated_caller(mods + L"fh2wheel.dll", mods, root), "wheel DLL in mods folder sees native XInput");
    check(!translated_caller(root + L"azimuth.exe", mods, root), "launcher sees native XInput");
    check(!translated_caller(root + L"other.dll", mods, root), "unrelated loader DLL sees native XInput");
    check(!translated_caller(root + L"other\\azimuth-bridge.dll", mods, root), "substring no longer authorizes arbitrary DLLs");
    check(!translated_caller(root + L"fh3-mods-other\\mod.dll", mods, root), "mod folder prefix boundary respected");
    std::puts("PASS: device classification, COM ownership, and native wheel/launcher caller isolation");
}
