// =============================================================================
//
// RADIO - MAC acceptance
//
// Reference CRC, exact wire bytes and frame boundary cases.
//
// =============================================================================

#include "frame.h"
#include <cassert>
#include <vector>
#include <cstdio>
using namespace cyberspace;
static std::vector<uint8_t> air;
static size_t stop_at = size_t( -1 );
bool radio_tx( uint8_t b ) {
    if( air.size() == stop_at ) return false;
    air.push_back( b );
    return true;
}
bool radio_rx( uint8_t& ) {
    return false;
}

static unsigned receive( const std::vector<uint8_t>& wire, Frame& out ) {
    Decoder d;
    unsigned n = 0;
    for( auto b : wire ) if( d.feed( b, out ) ) ++n;
    return n;
}
int main() {
    uint16_t crc = 0xFFFF;
    for( auto c : "123456789" ) if( c ) crc = crc16_update( crc, uint8_t( c ) );
    assert( crc == 0x29B1 );
    Frame f, out;
    memset( f.destination, 0xFF, 8 );
    f.length = 12;
    memcpy( f.payload, "Hello World!", 12 );
    const std::vector<uint8_t> reference = {
        0x7E, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 12,
        0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x57, 0x6F, 0x72, 0x6C, 0x64, 0x21, 0xE4, 0xD5, 0x7E};
    assert( send( f ) && air == reference );
    assert( receive( air, out ) == 1 && out.length == 12 && !memcmp( out.payload, f.payload, 12 ) );
    // Independently calculated reference CRC; corrupt every bit of every body byte.
    for( size_t i = 1; i + 1 < air.size(); ++i ) {
        for( unsigned bit = 0; bit < 8; ++bit ) {
            auto bad = air;
            bad[i] ^= uint8_t( 1u << bit );
            out.length = 99;
            assert( receive( bad, out ) == 0 && out.length == 99 );
        }
    }
    for( size_t length = 0; length <= 255; ++length ) {
        Frame x;
        x.length = uint8_t( length );
        x.source[0] = flag;
        x.destination[7] = escape;
        for( size_t j = 0; j < length; ++j ) x.payload[j] = uint8_t( j );
        air.clear();
        assert( send( x ) );
        assert( air.size() <= max_wire );
        assert( receive( air, out ) == 1 && out.length == length );
        assert( !memcmp( x.source, out.source, 8 ) && !memcmp( x.destination, out.destination, 8 ) );
        assert( !memcmp( x.payload, out.payload, length ) );
    }
    air.clear();
    stop_at = 10;
    assert( !send( f ) && air.size() == 10 );
    stop_at = size_t( -1 );
    assert( send( f ) );
    assert( receive( air, out ) == 1 );
    puts( "PASS: CRC reference, exact wire, every single-bit corruption, all 256 payload lengths, TX failure and resync" );
}
