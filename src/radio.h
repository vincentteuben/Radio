#pragma once
#include <stdint.h>

// Explicit, single-byte operations. False means no byte received or no
// confirmed transmission. On false, radio_rx leaves byte unchanged.
bool radio_tx( uint8_t byte );
bool radio_rx( uint8_t& byte );
