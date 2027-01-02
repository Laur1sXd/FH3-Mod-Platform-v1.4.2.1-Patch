#pragma once
#include <stdint.h>

// Published through FH3ModApi::get_interface("FH3ModPlatform.SellCarDispatch",1).
// Attests only the platform's installed Sell Car dispatcher entry and handler;
// consumers must still validate the game's original bytes and actual relay.
struct FH3SellCarDispatch {
    uint32_t size;
    int (*owns_hook)(const void* game_entry, const void* relay_target);
};
