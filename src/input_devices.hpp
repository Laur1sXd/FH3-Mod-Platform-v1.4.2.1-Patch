#pragma once

#include <windows.h>
#include <cstdint>
#include <string>

namespace fh3platform::input_devices {

// WinRT ABI: FromGameController takes IGameController, not IRawGameController.
inline constexpr IID controller_iid = {0x1baf6522, 0x5f64, 0x42c5, {0x82, 0x67, 0xb9, 0xfe, 0x22, 0x15, 0xbf, 0xbd}};
inline constexpr IID gamepad_statics_iid = {0x42676dc5, 0x0856, 0x47c4, {0x92, 0x13, 0xb3, 0x95, 0x50, 0x4c, 0x3a, 0x3c}};
inline constexpr IID wheel_statics_iid = {0xe666bcaa, 0xedfd, 0x4323, {0xa9, 0xf6, 0x3c, 0x38, 0x40, 0x48, 0xd1, 0xed}};

template <class F> F slot(void* o, int i) { return reinterpret_cast<F>((*static_cast<void***>(o))[i]); }
inline void release(void* o) { if (o) slot<ULONG(WINAPI*)(void*)>(o, 2)(o); }

enum class Type { unknown, absent, present };
// Failure is not evidence that a device is not a wheel.
inline Type classify(void* raw, void* statics) {
    if (!raw || !statics) return Type::unknown;
    void* controller = nullptr;
    const HRESULT qi = slot<HRESULT(WINAPI*)(void*, REFIID, void**)>(raw, 0)(raw, controller_iid, &controller);
    if (FAILED(qi) || !controller) { release(controller); return Type::unknown; }
    void* typed = nullptr;
    const HRESULT hr = slot<HRESULT(WINAPI*)(void*, void*, void**)>(statics, 6)(statics, controller, &typed);
    const Type found = FAILED(hr) ? Type::unknown : typed ? Type::present : Type::absent;
    release(typed);
    release(controller);
    return found;
}

inline bool known_sony_pad(uint16_t vid, uint16_t pid) {
    return vid == 0x054c && (pid == 0x05c4 || pid == 0x09cc || pid == 0x0ba0 || pid == 0x0ce6 || pid == 0x0df2);
}

inline bool eligible(void* raw, void* wheels, void* gamepads, uint16_t vid, uint16_t pid) {
    // Wheels take priority even if a driver also exposes a gamepad interface.
    if (classify(raw, wheels) != Type::absent) return false;
    // Do not guess from axis/button counts or vendor alone: pedals, shifters and
    // wheels without a WGI RacingWheel interface must also stay native.
    return known_sony_pad(vid, pid) || classify(raw, gamepads) == Type::present;
}

inline bool virtual_pad_wanted(bool native, bool real, bool raw, bool hid, bool keyboard) {
    return !native && ((!real && (raw || hid)) || keyboard);
}

template<class Invoke> bool transition(bool want, bool& connected, Invoke invoke) {
    if (want == connected) return true;
    if (FAILED(invoke(want))) return false;
    connected = want;
    return true;
}

// Paths are normalized to lower case by the caller. Only the known Extra
// Options bridge needs translation outside fh3-mods; native wheel/loader DLLs
// must receive the real XInput state.
inline bool translated_caller(const std::wstring& path, const std::wstring& mods, const std::wstring& game) {
    if (path.size() > mods.size() && path.compare(0, mods.size(), mods) == 0) {
        const auto slash = path.find_last_of(L'\\');
        return path.substr(slash == std::wstring::npos ? 0 : slash + 1) != L"fh2wheel.dll";
    }
    return path == game + L"azimuth-tls.dll";
}
} // namespace fh3platform::input_devices
