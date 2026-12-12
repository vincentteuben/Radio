#pragma once
#include "../../radio.h"

// Open a local byte log and begin listening at its current tail.
// Each process has its own RX cursor; own transmissions are included.
bool radio_null_boot( const char* path );
void radio_null_shutdown();
