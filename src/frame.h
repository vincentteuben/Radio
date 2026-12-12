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
//   Body and CRC are escaped on the wire.
//
// =============================================================================

#pragma once
#include "radio.h"
#include <stddef.h>
#include <string.h>

namespace cyberspace {
constexpr uint8_t flag = 0x7E, escape = 0x7D;
constexpr size_t header_size = 17, crc_size = 2, max_body = 274, max_wire = 550;
struct Frame {
    uint8_t source[8]{};
    uint8_t destination[8]{};
    uint8_t length = 0;
    uint8_t payload[255]{};
};

inline uint16_t crc16_update( uint16_t crc, uint8_t b ) {
    crc ^= uint16_t( uint16_t( b ) << 8 );
    for( uint8_t i = 0; i < 8; ++i )
        crc = uint16_t( (uint16_t( crc << 1 )) ^ ((crc & 0x8000u) ? 0x1021u : 0u) );
    return crc;
}

inline bool send( const Frame& f ) {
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
    return put( uint8_t( crc >> 8 ) ) && put( uint8_t( crc ) ) && radio_tx( flag );
}

class Decoder {
    uint8_t body[max_body]{};
    size_t count = 0;
    uint16_t crc = 0xFFFF;
    bool active = false, escaped = false, invalid = false;
public:
    // Output is untouched on false; a delimiter always re-synchronizes.
    bool feed( uint8_t b, Frame& out ) {
        if( b == flag ) {
            bool ok = active && !invalid && !escaped && count >= header_size + crc_size
                && count == header_size + size_t( body[16] ) + crc_size
                && crc == uint16_t( (uint16_t( body[count-2] ) << 8) | body[count-1] );
            if( ok ) {
                memcpy( out.source, body, 8 );
                memcpy( out.destination, body + 8, 8 );
                out.length = body[16];
                memset( out.payload, 0, sizeof( out.payload ) );
                memcpy( out.payload, body + header_size, out.length );
            }
            active = true;
            escaped = invalid = false;
            count = 0;
            crc = 0xFFFF;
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
        if( count < header_size || count < header_size + size_t( body[16] ) )
            crc = crc16_update( crc, b );
        body[count++] = b;
        if( count >= header_size && count > header_size + size_t( body[16] ) + crc_size )
            invalid = true;
        return false;
    }
    bool receive( Frame& out ) {
        uint8_t b;
        return radio_rx( b ) && feed( b, out );
    }
};
}
