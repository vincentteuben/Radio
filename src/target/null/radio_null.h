// =============================================================================
//
// |              ____      _    ____ ___ ___                        |
// |             |  _ \    / \  |  _ \_ _/ _ \                       |
// |             | |_) |  / _ \ | | | | | | |                        |
// |             |  _ <  / ___ \| |_| | | |_| |                      |
// |             |_| \_\/_/   \_\____/___\___/                       |
//
// RADIO - NULL target
//
// Local byte log for offline tests, with independent RX cursors.
//
//   +-----------+      +----------------+      +-----------+
//   | Station A | <--> | Local byte log | <--> | Station B |
//   +-----------+      +----------------+      +-----------+
//
// =============================================================================

#pragma once
#include "../../radio.h"

// Open a local byte log and begin listening at its current tail.
// Each process has its own RX cursor; own transmissions are included.
bool radio_null_boot( const char* path );
void radio_null_shutdown();
