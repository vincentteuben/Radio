// =============================================================================
//
// RADIO - local MAC timing contract
//
// Only offline targets implement these functions. The public byte API is unchanged.
//
// =============================================================================

#pragma once
#include <stdint.h>

uint64_t radio_mac_now_ms();
bool radio_mac_rx_wait( uint8_t& byte, uint32_t timeout_ms );
