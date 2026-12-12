// =============================================================================
//
// RADIO - Broadcast acceptance
//
// One sender, three independent local receivers.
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
    int ready[2], go[2];
    assert( pipe( ready ) == 0 && pipe( go ) == 0 );
    pid_t children[3];
    for( unsigned i = 0; i < 3; ++i ) {
        children[i] = fork();
        assert( children[i] >= 0 );
        if( children[i] == 0 ) {
            close( ready[0] );
            close( go[1] );
            uint8_t own[8]{};
            own[7] = uint8_t( i + 1 );
            assert( radio_null_boot( argv[1] ) );
            assert( write( ready[1], "R", 1 ) == 1 );
            char token;
            assert( read( go[0], &token, 1 ) == 1 );
            Decoder decoder;
            Frame rx;
            unsigned accepted = 0;
            for( unsigned j = 0; j < 33; ++j ) {
                if( !decoder.receive( rx ) ) continue;
                uint8_t broadcast[8], zero[8]{};
                memset( broadcast, 0xFF, 8 );
                assert( memcmp( rx.destination, broadcast, 8 ) == 0 );
                assert( memcmp( rx.source, zero, 8 ) == 0 );
                assert( memcmp( rx.destination, own, 8 ) != 0 );
                assert( rx.length == 12 && memcmp( rx.payload, "Hello World!", 12 ) == 0 );
                ++accepted;
                printf( "RX NODE %016llX PID %ld: %.*s\n", static_cast<unsigned long long>( own[7] ),
                       static_cast<long>( getpid() ), int( rx.length ), reinterpret_cast<const char*>( rx.payload ) );
                fflush( stdout );
            }
            assert( accepted == 1 );
            uint8_t b = 0xAA;
            assert( !radio_rx( b ) && b == 0xAA );
            radio_null_shutdown();
            _exit( 0 );
        }
    }
    close( ready[1] );
    close( go[0] );
    for( unsigned i = 0; i < 3; ++i ) {
        char token;
        assert( read( ready[0], &token, 1 ) == 1 );
    }
    assert( radio_null_boot( argv[1] ) );
    Frame tx;
    memset( tx.destination, 0xFF, 8 );
    tx.length = 12;
    memcpy( tx.payload, "Hello World!", 12 );
    assert( send( tx ) );
    radio_null_shutdown();
    printf( "TX NODE 0000000000000000 PID %ld: Hello World!\n", static_cast<long>( getpid() ) );
    fflush( stdout );
    assert( write( go[1], "GGG", 3 ) == 3 );
    for( auto pid : children ) {
        int status;
        assert( waitpid( pid, &status, 0 ) == pid && WIFEXITED( status ) && WEXITSTATUS( status ) == 0 );
    }
    std::ifstream in( argv[1], std::ios::binary );
    std::vector<uint8_t> air( (std::istreambuf_iterator<char>( in )), {} );
    const uint8_t expected[] = {
        0x7E, 0, 0, 0, 0, 0, 0, 0, 0,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x0C,
        0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x57, 0x6F, 0x72, 0x6C, 0x64, 0x21, 0xE4, 0xD5, 0x7E
    };
    assert( air.size() == sizeof( expected ) && memcmp( air.data(), expected, sizeof( expected ) ) == 0 );
    printf( "CYBERSPACE (%zu bytes):", air.size() );
    for( auto b : air ) printf( " %02X", unsigned( b ) );
    puts( "\nPASS: one broadcast, three independent receivers, exact channel bytes" );
}
