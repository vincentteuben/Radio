// =============================================================================
//
// |              ____      _    ____ ___ ___                        |
// |             |  _ \    / \  |  _ \_ _/ _ \                       |
// |             | |_) |  / _ \ | | | | | | |                        |
// |             |  _ <  / ___ \| |_| | | |_| |                      |
// |             |_| \_\/_/   \_\____/___\___/                       |
//
// RADIO - MAC frame
//
// Encode, transmit and decode escaped frames with CRC-16.
//
//   +------+--------+--------+-----+---------+-----+------+
//   | FLAG | SOURCE |  DEST  | LEN | PAYLOAD | CRC | FLAG |
//   +------+--------+--------+-----+---------+-----+------+
//    1 byte  8 bytes  8 bytes   1     0..255     2     1
//   Local ACK extension (optional): CONTROL + 32-bit SEQUENCE before CRC.
//   Body, extension and CRC are escaped on the wire.
//
// =============================================================================

#pragma once
#include "radio.h"
#include <stddef.h>
#include <string.h>

namespace cyberspace {

constexpr uint8_t flag = 0x7E, escape = 0x7D;
constexpr size_t header_size = 17, crc_size = 2, max_body = 279, max_wire = 560;
enum class Control : uint8_t { data = 0, request = 1, ack = 2 };

struct Frame {
    uint8_t source[8]{};
    uint8_t destination[8]{};
    uint8_t length = 0;
    uint8_t payload[255]{};
    Control control = Control::data;
    uint32_t sequence = 0;
};

inline uint16_t crc16_update( uint16_t crc, uint8_t b ) {
    crc ^= uint16_t( uint16_t( b ) << 8 );
    for( uint8_t i = 0; i < 8; ++i )
        crc = uint16_t( (uint16_t( crc << 1 )) ^ ((crc & 0x8000u) ? 0x1021u : 0u) );
    return crc;
}

inline bool send( const Frame& f ) {
    if( f.control != Control::data &&
        ((f.control != Control::request && f.control != Control::ack) ||
         !f.sequence || (f.control == Control::ack && f.length))) return false;
    if( !radio_tx( flag ) ) return false;
    auto put = []( uint8_t b ) {
        return (b == flag || b == escape)
            ? radio_tx( escape ) && radio_tx( uint8_t( b ^ 0x20 ) )
            : radio_tx( b );
    };
    uint16_t crc = 0xFFFF;
    auto data = [&]( uint8_t b ) {
        crc = crc16_update( crc, b );
        return put( b );
    };
    for( auto b : f.source ) if( !data( b ) ) return false;
    for( auto b : f.destination ) if( !data( b ) ) return false;
    if( !data( f.length ) ) return false;
    for( size_t i = 0; i < f.length; ++i ) if( !data( f.payload[i] ) ) return false;
    if( f.control != Control::data ) {
        if( !data( uint8_t( f.control ) ) ) return false;
        for( int shift = 24; shift >= 0; shift -= 8 )
            if( !data( uint8_t( f.sequence >> shift ) ) ) return false;
    }
    return put( uint8_t( crc >> 8 ) ) && put( uint8_t( crc ) ) && radio_tx( flag );
}

class Decoder {
    uint8_t body[max_body]{};
    size_t count = 0;
    bool active = false, escaped = false, invalid = false;

public:
    // Output is untouched on false; a delimiter always re-synchronizes.
    bool feed( uint8_t b, Frame& out ) {
        if( b == flag ) {
            bool ok = active && !invalid && !escaped && count >= header_size + crc_size;
            const size_t end = header_size + size_t( body[16] );
            Control control = Control::data;
            uint32_t sequence = 0;
            if( ok && count == end + 5 + crc_size ) {
                control = Control( body[end] );
                for( size_t i = 1; i <= 4; ++i ) sequence = (sequence << 8) | body[end+i];
                ok = sequence && (control == Control::request ||
                     (control == Control::ack && body[16] == 0));
            } else if( ok ) ok = count == end + crc_size;
            if( ok ) {
                uint16_t crc = 0xFFFF;
                for( size_t i = 0; i < count-2; ++i ) crc = crc16_update( crc, body[i] );
                ok = crc == uint16_t( (uint16_t( body[count-2] ) << 8) | body[count-1] );
            }
            if( ok ) {
                memcpy( out.source, body, 8 );
                memcpy( out.destination, body + 8, 8 );
                out.length = body[16];
                out.control = control;
                out.sequence = sequence;
                memset( out.payload, 0, sizeof( out.payload ) );
                memcpy( out.payload, body + header_size, out.length );
            }
            active = true;
            escaped = invalid = false;
            count = 0;
            return ok;
        }
        if( !active || invalid ) return false;
        if( escaped ) {
            escaped = false;
            if( b != (flag ^ 0x20) && b != (escape ^ 0x20) ) {
                invalid = true;
                return false;
            }
            b ^= 0x20;
        } else if( b == escape ) {
            escaped = true;
            return false;
        }
        if( count == max_body ) {
            invalid = true;
            return false;
        }
        body[count++] = b;
        if( count >= header_size && count > header_size + size_t( body[16] ) + 5 + crc_size )
            invalid = true;
        return false;
    }
    // Consume a single byte; partial frames remain in the decoder.
    bool receive( Frame& out ) {
        uint8_t b;
        return radio_rx( b ) && feed( b, out );
    }
};
}
