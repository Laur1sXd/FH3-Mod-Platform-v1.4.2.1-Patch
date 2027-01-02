#pragma once
#include <mutex>

class InputCaptureSlot {
    std::mutex mutex;
    void* owner = nullptr;
    void (*callback)(void*, DWORD, void*) = nullptr;
public:
    int add(void* who, void (*fn)(void*, DWORD, void*)) {
        if (!who || !fn) return 0;
        std::scoped_lock lock{mutex};
        if (owner && owner != who) return 0;
        owner = who; callback = fn; return 1;
    }
    void remove(void* who) {
        std::scoped_lock lock{mutex};
        if (owner == who) { owner = nullptr; callback = nullptr; }
    }
    void apply(DWORD index, void* state) {
        std::scoped_lock lock{mutex};
        if (callback) callback(owner, index, state);
    }
};
