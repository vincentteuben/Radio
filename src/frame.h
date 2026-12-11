#pragma once
#include "radio.h"
#include <stddef.h>
#include <string.h>

namespace cyberspace {
constexpr uint8_t flag = 0x7E, escape = 0x7D;
constexpr size_t header_size = 17, max_body = 272;
struct Frame {
    uint8_t destination[8]{};
    uint8_t source[8]{};
    uint8_t length = 0;
    uint8_t payload[255]{};
};

inline bool send(const Frame& f) {
    if (!radio_tx(flag)) return false;
    auto put = [](uint8_t b) {
        return (b == flag || b == escape)
            ? radio_tx(escape) && radio_tx(uint8_t(b ^ 0x20))
            : radio_tx(b);
    };
    for (auto b : f.destination) if (!put(b)) return false;
    for (auto b : f.source) if (!put(b)) return false;
    if (!put(f.length)) return false;
    for (size_t i = 0; i < f.length; ++i) if (!put(f.payload[i])) return false;
    return radio_tx(flag);
}

class Decoder {
    uint8_t body[max_body]{};
    size_t count = 0;
    bool active = false, escaped = false, invalid = false;
public:
    // One byte in; true only for a complete structurally valid frame.
    // Output is untouched on false. A flag always re-synchronizes.
    bool feed(uint8_t b, Frame& out) {
        if (b == flag) {
            bool ok = active && !invalid && !escaped && count >= header_size
                && count == header_size + body[16];
            if (ok) {
                Frame f;
                memcpy(f.destination, body, 8);
                memcpy(f.source, body + 8, 8);
                f.length = body[16];
                memcpy(f.payload, body + header_size, f.length);
                out = f;
            }
            active = true; escaped = invalid = false; count = 0;
            return ok;
        }
        if (!active || invalid) return false;
        if (escaped) {
            escaped = false;
            if (b != (flag ^ 0x20) && b != (escape ^ 0x20)) {
                invalid = true; return false;
            }
            b ^= 0x20;
        } else if (b == escape) {
            escaped = true; return false;
        }
        if (count == max_body) { invalid = true; return false; }
        body[count++] = b;
        if (count >= header_size && count > header_size + body[16]) invalid = true;
        return false;
    }
    // Consume at most one radio byte. False can mean partial frame or no data.
    bool receive(Frame& out) {
        uint8_t b;
        return radio_rx(b) && feed(b, out);
    }
};
}
