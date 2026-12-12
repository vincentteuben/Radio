// =============================================================================
//
// RADIO - local MAC timing contract
//
// Offline targets provide real timing; the one-shot public station supplies
// inert stubs and never enters ACK wait. The byte API remains unchanged.
//
// =============================================================================

#pragma once
#include <stdint.h>

uint64_t radio_mac_now_ms();
bool radio_mac_rx_wait( uint8_t& byte, uint32_t timeout_ms );
