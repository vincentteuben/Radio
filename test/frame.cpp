// =============================================================================
//
// RADIO - Frame acceptance
//
// Separate local TX and RX processes; frame and resync checks.
//
// =============================================================================

#include "frame.h"
#include "radio_null.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
using namespace cyberspace;

int main( int argc, char** argv ) {
    assert( argc == 2 );
    Frame f;
    memset( f.destination, 0xFF, 8 );
    const uint8_t id[] = {0x13, 0x37, 0xF7, 0x4A, 0x49, 0xAF, 0x75, 0x4D};
    memcpy( f.source, id, 8 );
    f.length = 12;
    memcpy( f.payload, "Hello World!", 12 );
    int ready[2], go[2];
    assert( pipe( ready ) == 0 && pipe( go ) == 0 );
    pid_t pid = fork();
    assert( pid >= 0 );
    if( pid == 0 ) {
        close( ready[0] );
        close( go[1] );
        assert( radio_null_boot( argv[1] ) );
        assert( write( ready[1], "R", 1 ) == 1 );
        char c;
        assert( read( go[0], &c, 1 ) == 1 );
        Decoder d;
        Frame rx;
        int received = 0;
        for( size_t i = 0; i < 2048; ++i ) if( d.receive( rx ) ) {
            if( received == 0 ) {
                assert( rx.length == 12 && memcmp( rx.payload, f.payload, 12 ) == 0 );
                assert( memcmp( rx.source, id, 8 ) == 0 && memcmp( rx.destination, f.destination, 8 ) == 0 );
            } else if( received == 1 ) {
                assert( rx.length == 0 );
            } else if( received == 2 ) {
                assert( rx.length == 255 );
                for( unsigned j = 0; j < 255; ++j ) assert( rx.payload[j] == j );
                assert( rx.source[0] == flag && rx.source[1] == escape );
            } else assert( false );
            ++received;
        }
        assert( received == 3 );
        radio_null_shutdown();
        _exit( 0 );
    }
    close( ready[1] );
    close( go[0] );
    char c;
    assert( read( ready[0], &c, 1 ) == 1 );
    assert( radio_null_boot( argv[1] ) );
    assert( send( f ) );
    assert( radio_tx( flag ) && radio_tx( escape ) && radio_tx( 0x01 ) ); // malformed
    Frame empty;
    assert( send( empty ) );
    Frame full;
    full.length = 255;
    full.source[0] = flag;
    full.source[1] = escape;
    for( unsigned i = 0; i < 255; ++i ) full.payload[i] = uint8_t( i );
    assert( send( full ) );
    assert( write( go[1], "G", 1 ) == 1 );
    int status;
    assert( waitpid( pid, &status, 0 ) == pid && WIFEXITED( status ) && WEXITSTATUS( status ) == 0 );
    radio_null_shutdown();
    std::ifstream in( argv[1], std::ios::binary );
    std::vector<uint8_t> air( (std::istreambuf_iterator<char>( in )), {} );
    assert( air.size() >= 33 && air[0] == flag && air[32] == flag );
    Decoder late;
    Frame rx;
    int frames = 0;
    for( size_t i = 10; i < air.size(); ++i ) if( late.feed( air[i], rx ) ) ++frames;
    assert( frames == 2 );
    Decoder bad;
    Frame untouched;
    untouched.length = 99;
    assert( !bad.feed( flag, untouched ) );
    for( size_t i = 0; i < max_body + 10; ++i ) assert( !bad.feed( 1, untouched ) );
    assert( !bad.feed( flag, untouched ) && untouched.length == 99 );
    for( size_t i = 0; i < 33; ++i ) {
        bool ok = bad.feed( air[i], rx );
        assert( ok == (i == 32) );
    }
    assert( rx.length == 12 );
    puts( "PASS: separate TX/RX processes, addressed Hello World!, empty and 255-byte frames" );
    puts( "PASS: binary escaping, malformed escape, late join, overflow, resync" );
    printf( "HELLO WORLD WIRE (%zu bytes):", size_t( 33 ) );
    for( size_t i = 0; i < 31; ++i ) printf( " %02X", unsigned( air[i] ) );
    puts( "\nPASS: raw local cyberspace bytes read from disk" );
}
