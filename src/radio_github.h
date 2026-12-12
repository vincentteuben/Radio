// =============================================================================
//
// |              ____      _    ____ ___ ___                        |
// |             |  _ \    / \  |  _ \_ _/ _ \                       |
// |             | |_) |  / _ \ | | | | | | |                        |
// |             |  _ <  / ___ \| |_| | | |_| |                      |
// |             |_| \_\/_/   \_\____/___\___/                       |
//
// RADIO - GitHub target contract
//
// The host provides explicit channel reads, CAS writes and a UTC clock.
//
//   +-------+      +---------+      +----------------+
//   | Radio | <--> |  Host   | <--> | Channel log    |
//   +-------+      +---------+      +----------------+
//
// =============================================================================

#pragma once
#include "radio.h"
#include <stddef.h>
#include <string>

// Portable protocol core; the platform adapter supplies GitHub Contents API
// read/CAS write and a trusted UTC clock. No background I/O.
namespace radio_github {
constexpr size_t capacity = 32;
struct Transmission {
    uint32_t sequence;
    uint64_t unix_seconds;
    uint8_t byte;
};
struct Channel {
    Transmission transmissions[capacity]{};
    size_t count = 0;
    std::string blob_sha;
};
struct Host {
    virtual ~Host() = default;
    // Read main:cyberspace/channel1.json, validate fixed metadata and exact
    // JSON schema; reject more than capacity records or invalid byte strings.
    virtual bool read( Channel& out ) = 0;
    // Replace channel using its original blob_sha as CAS precondition.
    // True ONLY after confirmed write. Never retry automatically.
    virtual bool write( const Channel& replacement ) = 0;
    virtual bool utc_now( uint64_t& unix_seconds ) = 0;
};
// Boot live: snapshot current tail. RX includes own transmissions.
bool boot( Host& host );
}
