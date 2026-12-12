// =============================================================================
//
// RADIO - ACK acceptance station
//
// =============================================================================

#include "mac.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <unistd.h>
#ifdef RADIO_NULL_TEST
#include "radio_null.h"
#include <iostream>
#endif
using namespace cyberspace;

int main( int argc, char** argv ) {
#ifdef RADIO_NULL_TEST
    assert( argc == 3 && radio_null_boot( argv[2] ) );
    puts( "ONLINE" );
    fflush( stdout );
    std::string command;
    assert( bool( std::getline( std::cin, command ) ) && command == "GO" );
#else
    assert( argc == 2 );
#endif
    const std::string role = argv[1];
    Mac mac( role == "rx" ? 2 : 1 );
    const uint8_t data[] = {0, 0x7D, 0x7E, 0xFF};
    if( role == "rx" ) {
        Frame out;
        const auto start = radio_mac_now_ms();
        while( !mac.receive( out ) ) {
            assert( radio_mac_now_ms() - start < 3000 );
            usleep( 1000 );
        }
        assert( out.length == sizeof( data ) && !memcmp( out.payload, data, sizeof( data ) ) );
        fputs( "RX PAYLOAD OK\n", stderr );
    } else {
        const bool ok = mac.unicast( 2, data, sizeof( data ), true );
        assert( ok == (role == "tx") );
        fputs( ok ? "TX ACK OK\n" : "TX ACK TIMEOUT\n", stderr );
    }
#ifdef RADIO_NULL_TEST
    radio_null_shutdown();
#else
    close( STDOUT_FILENO );
    uint8_t byte;
    while( radio_rx( byte ) ) {}
#endif
}
