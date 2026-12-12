// =============================================================================
//
// |              ____      _    ____ ___ ___                        |
// |             |  _ \    / \  |  _ \_ _/ _ \                       |
// |             | |_) |  / _ \ | | | | | | |                        |
// |             |  _ <  / ___ \| |_| | | |_| |                      |
// |             |_| \_\/_/   \_\____/___\___/                       |
//
// RADIO - MAC service
//
//             unicast()   broadcast()   receive()
//
// =============================================================================

#pragma once
#include "frame.h"
#include "mac_wait.h"

namespace cyberspace {

class Mac {

    // Address and timing policy.
    static constexpr uint64_t all = UINT64_MAX;
    static constexpr uint32_t ack_timeout_ms = 1000;

    // Per-station state; one caller and one outstanding request.
    uint64_t address;
    uint32_t sequence = 0;
    Decoder decoder;

    // Bounded receive queue used while waiting for a local ACK.
    Frame pending[4]{};
    unsigned head = 0, count = 0;

    // EUIDs use big-endian wire order, independent of host byte order.
    static void encode( uint8_t (&bytes)[8], uint64_t value ) {
        for( int i = 7; i >= 0; --i ) {
            bytes[i] = uint8_t( value );
            value >>= 8;
        }
    }

    static uint64_t decode( const uint8_t (&bytes)[8] ) {
        uint64_t value = 0;
        for( auto b : bytes ) value = (value << 8) | b;
        return value;
    }

    bool transmit( uint64_t destination, const uint8_t* payload, size_t length,
                   Control control = Control::data, uint32_t id = 0 ) {
        if( address == all || length > 255 || (length && !payload) ) return false;
        Frame frame;
        encode( frame.source, address );
        encode( frame.destination, destination );
        frame.length = uint8_t( length );
        frame.control = control;
        frame.sequence = id;
        if( length ) memcpy( frame.payload, payload, length );
        return send( frame );
    }

    bool addressed( const Frame& frame ) const {
        const auto src = decode( frame.source );
        const auto dst = decode( frame.destination );
        if( src == all || address == all ) return false;
        if( frame.control == Control::data ) return dst == address || dst == all;
        return dst == address && src != address;
    }

    void acknowledge( const Frame& frame ) {
        if( frame.control == Control::request )
            transmit( decode( frame.source ), nullptr, 0, Control::ack, frame.sequence );
    }

public:
    explicit Mac( uint64_t own ) : address( own ) {}

    bool unicast( uint64_t destination, const uint8_t* data, size_t length, bool ack = false ) {
        if( destination == all || (ack && destination == address) ) return false;
        if( !ack ) return transmit( destination, data, length );
        if( ++sequence == 0 ) ++sequence;
        if( !transmit( destination, data, length, Control::request, sequence ) ) return false;
        // No retransmission: wait only for the current peer and sequence.
        const uint64_t start = radio_mac_now_ms();
        while( radio_mac_now_ms() - start < ack_timeout_ms ) {
            const auto elapsed = radio_mac_now_ms() - start;
            if( elapsed >= ack_timeout_ms ) break;
            uint8_t byte;
            if( !radio_mac_rx_wait( byte, uint32_t( ack_timeout_ms - elapsed ) ) ) break;
            Frame frame;
            if( !decoder.feed( byte, frame ) || !addressed( frame ) ) continue;
            if( frame.control == Control::ack ) {
                if( decode( frame.source ) == destination && frame.sequence == sequence ) return true;
            } else if( count < 4 ) {
                // Acknowledge only frames that fit in the pending queue.
                pending[(head + count) % 4] = frame;
                ++count;
                acknowledge( frame );
            }
        }
        return false;
    }

    bool broadcast( const uint8_t* data, size_t length ) {
        return transmit( all, data, length );
    }

    bool receive( Frame& out ) {
        // Deliver frames buffered during ACK wait before reading new bytes.
        if( count ) {
            out = pending[head];
            head = (head + 1) % 4;
            --count;
            return true;
        }
        uint8_t byte;
        Frame frame;
        while( radio_rx( byte ) ) {
            if( !decoder.feed( byte, frame ) || !addressed( frame ) ||
                frame.control == Control::ack ) continue;
            acknowledge( frame );
            out = frame;
            return true;
        }
        return false;
    }
};
}
