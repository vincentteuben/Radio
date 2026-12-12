// =============================================================================
//
// RADIO - MAC service
//
// Local station identity, addressed TX and filtered RX.
//
// =============================================================================

#pragma once
#include "frame.h"

namespace cyberspace {
class Mac {
    uint8_t address[8]{};
    Decoder decoder;
public:
    explicit Mac( const uint8_t (&own)[8] ) {
        memcpy( address, own, 8 );
    }

    bool transmit( const uint8_t (&destination)[8], const uint8_t* payload, size_t length ) {
        if( length > 255 || (length && !payload) ) return false;
        Frame frame;
        memcpy( frame.source, address, 8 );
        memcpy( frame.destination, destination, 8 );
        frame.length = uint8_t( length );
        if( length ) memcpy( frame.payload, payload, length );
        return send( frame );
    }

    bool feed( uint8_t byte, Frame& out ) {
        Frame frame;
        if( !decoder.feed( byte, frame ) ) return false;
        const uint8_t broadcast[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
        if( memcmp( frame.destination, address, 8 ) &&
            memcmp( frame.destination, broadcast, 8 ) ) return false;
        out = frame;
        return true;
    }

    bool receive( Frame& out ) {
        uint8_t byte;
        return radio_rx( byte ) && feed( byte, out );
    }
};
}
