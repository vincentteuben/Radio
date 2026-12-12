// =============================================================================
//
// RADIO - RX-only monitor
//
// Independent wire inspection and CRC validation.
//
// =============================================================================

// Independent wire inspector. Deliberately does not include frame.h.
#include "radio.h"
#include <cstdint>
#include <cstdio>
#include <vector>

using Bytes = std::vector<uint8_t>;

static void hex( const Bytes& v, size_t start, size_t end ) {
    for( size_t i = start; i < end; ++i ) printf( "%02X", unsigned( v[i] ) );
}

// Independent nibble-table CRC implementation, CCITT-FALSE.
static uint16_t checksum( const Bytes& v, size_t n ) {
    static const uint16_t table[16] = {
        0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
        0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF
    };
    uint16_t r = 0xFFFF;
    for( size_t i = 0; i < n; ++i ) {
        r ^= uint16_t( unsigned( v[i] ) << 8 );
        for( int j = 0; j < 2; ++j ) r = uint16_t( (unsigned( r ) << 4) ^ table[r >> 12] );
    }
    return r;
}

static void inspect( const Bytes& raw, bool closed ) {
    printf( "RAW: " );
    hex( raw, 0, raw.size() );
    puts( "" );
    if( !closed ) {
        puts( "FRAME INVALID: truncated\n" );
        return;
    }
    Bytes body;
    for( size_t i = 1; i + 1 < raw.size(); ++i ) {
        uint8_t b = raw[i];
        if( b == 0x7D ) {
            ++i;
            if( i + 1 >= raw.size() || (raw[i] != 0x5D && raw[i] != 0x5E) ) {
                puts( "FRAME INVALID: escape\n" );
                return;
            }
            b = uint8_t( raw[i] ^ 0x20 );
        }
        body.push_back( b );
    }
    if( body.size() < 19 ) {
        puts( "FRAME INVALID: length\n" );
        return;
    }
    const size_t end = 17 + size_t( body[16] );
    const bool extended = body.size() == end + 7;
    if( body.size() != end + 2 && !extended ) {
        puts( "FRAME INVALID: length\n" );
        return;
    }
    if( extended ) {
        uint32_t seq = 0;
        for( size_t i = 1; i <= 4; ++i ) seq = (seq << 8) | body[end+i];
        if( !seq || (body[end] != 1 && (body[end] != 2 || body[16] != 0)) ) {
            puts( "FRAME INVALID: control\n" );
            return;
        }
        printf( "CONTROL: %s SEQ: %u\n", body[end] == 1 ? "ACK REQUEST" : "ACK", unsigned( seq ) );
    }
    printf( "SRC: " );
    hex( body, 0, 8 );
    puts( "" );
    printf( "DST: " );
    hex( body, 8, 16 );
    puts( "" );
    printf( "LEN: %u\nDATA: ", unsigned( body[16] ) );
    hex( body, 17, end );
    puts( "" );
    printf( "MSG: " );
    for( size_t i = 17; i < end; ++i ) {
        unsigned b = body[i];
        // Never allow control bytes or terminal escapes from the public ether.
        if( b >= 32 && b <= 126 && b != 92 ) putchar( int( b ) );
        else printf( "\\x%02X", b );
    }
    puts( "" );
    unsigned got = unsigned( body[body.size()-2] ) * 256 + body.back();
    unsigned expected = checksum( body, body.size()-2 );
    printf( "CRC RX: %04X\nCRC CALC: %04X\nCRC: %s\nFRAME %s\n\n",
           got, expected, got == expected ? "OK" : "FAIL",
           got == expected ? "VALID" : "INVALID" );
}

int main() {
    puts( "RADIO MONITOR — RX ONLY" );
    Bytes raw;
    bool active = false, oversize = false;
    uint8_t b;
    while( radio_rx( b ) ) {
        if( b == 0x7E ) {
            if( active && !oversize && raw.size() > 1 ) {
                raw.push_back( b );
                inspect( raw, true );
            }
            if( oversize ) puts( "FRAME INVALID: oversize" );
            active = true;
            oversize = false;
            raw.assign( 1, b );
        } else if( !active ) {
            printf( "UNFRAMED: %02X\n", unsigned( b ) );
        } else if( oversize ) {
            printf( "OVERSIZE BYTE: %02X\n", unsigned( b ) );
        } else {
            raw.push_back( b );
            if( raw.size() > 559 ) {
                printf( "RAW: " );
                hex( raw, 0, raw.size() );
                puts( "" );
                raw.clear();
                oversize = true;
            }
        }
        fflush( stdout );
    }
    if( oversize ) puts( "FRAME INVALID: oversize/truncated" );
    else if( active && raw.size() > 1 ) inspect( raw, false );
    return 0;
}
