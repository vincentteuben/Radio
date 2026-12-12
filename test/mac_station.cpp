// =============================================================================
//
// RADIO - Local acceptance station
//
// Independent MAC TX/RX process; stdout is the LocalLink wire.
//
// =============================================================================

#include "mac.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#ifdef RADIO_NULL_TEST
#include "radio_null.h"
#include <iostream>
#else
#include <thread>
#include <unistd.h>
#endif

using namespace cyberspace;

static void address( uint8_t (&id)[8], unsigned value ) {
    memset( id, value == 255 ? 0xFF : 0, 8 );
    id[7] = uint8_t( value );
}

static bool transmit( Mac& mac, unsigned dest, unsigned seq, bool sweep ) {
    uint8_t id[8], data[255]{};
    address( id, dest );
    size_t n = sweep ? seq % 256 : 6;
    if( sweep ) {
        for( size_t i = 0; i < n; ++i ) data[i] = uint8_t( i );
    } else {
        for( unsigned i = 0; i < 4; ++i ) data[i] = uint8_t( seq >> (24 - 8*i) );
        data[4] = 0x7D;
        data[5] = 0x7E;
    }
    return mac.transmit( id, data, n );
}

static void hex( std::string& line, const uint8_t* data, size_t size ) {
    const char* digits = "0123456789ABCDEF";
    for( size_t i = 0; i < size; ++i ) {
        line += digits[data[i] >> 4];
        line += digits[data[i] & 15];
    }
}

static void report( FILE* file, const Frame& frame ) {
    std::string line = "RX ";
    hex( line, frame.source, 8 );
    line += ' ';
    hex( line, frame.destination, 8 );
    line += ' ';
    hex( line, frame.payload, frame.length );
    fprintf( file, "%s\n", line.c_str() );
}

int main( int argc, char** argv ) {
#ifdef RADIO_NULL_TEST
    if( argc != 3 || !radio_null_boot( argv[1] ) ) return 1;
    uint8_t own[8];
    address( own, unsigned( std::stoul( argv[2] ) ) );
    Mac mac( own );
    puts( "ONLINE" );
    fflush( stdout );
    std::string command;
    while( std::getline( std::cin, command ) ) {
        if( command == "QUIT" ) break;
        unsigned dest, seq;
        if( sscanf( command.c_str(), "TX %u %u", &dest, &seq ) == 2 ) {
            puts( transmit( mac, dest, seq, false ) ? "TX OK" : "TX FAIL" );
        } else if( command == "RX" ) {
            Frame frame;
            uint8_t byte;
            while( radio_rx( byte ) ) if( mac.feed( byte, frame ) ) report( stdout, frame );
            puts( "DONE" );
        } else return 1;
        fflush( stdout );
    }
    radio_null_shutdown();
#else
    if( argc < 2 || (argc - 2) % 3 ) return 1;
    uint8_t own[8];
    address( own, unsigned( std::stoul( argv[1] ) ) );
    Mac tx( own ), rx( own );
    bool ok = true;
    std::thread sender( [&]() {
        unsigned seq = 0;
        for( int i = 2; i < argc && ok; i += 3 ) {
            unsigned dest = unsigned( std::stoul( argv[i] ) );
            unsigned count = unsigned( std::stoul( argv[i+1] ) );
            for( unsigned j = 0; j < count && ok; ++j )
                ok = transmit( tx, dest, seq++, argv[i+2][0] == 's' );
        }
        close( STDOUT_FILENO );
    } );
    Frame frame;
    uint8_t byte;
    while( radio_rx( byte ) ) if( rx.feed( byte, frame ) ) report( stderr, frame );
    sender.join();
    if( !ok ) return 1;
#endif
    return 0;
}
