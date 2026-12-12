// =============================================================================
//
// |              ____      _    ____ ___ ___                        |
// |             |  _ \    / \  |  _ \_ _/ _ \                       |
// |             | |_) |  / _ \ | | | | | | |                        |
// |             |  _ <  / ___ \| |_| | | |_|                        |
// |             |_| \_\/_/   \_\____/___\___/                       |
//
// RADIO - one-shot native MAC station
//             MAC <--> bounded wire buffer <--> host transport
//
// =============================================================================

#include "mac.h"
#include <iostream>
#include <string>
#include <vector>

namespace {
    std::vector<uint8_t> wire;
    size_t cursor = 0;
    bool sending = false;

    int digit( char c ) {
        if( c >= '0' && c <= '9' ) return c - '0';
        if( c >= 'A' && c <= 'F' ) return c - 'A' + 10;
        if( c >= 'a' && c <= 'f' ) return c - 'a' + 10;
        return -1;
    }

    bool address( const std::string& s, uint64_t& out ) {
        if( s.size() != 16 ) return false;
        out = 0;
        for( char c : s ) {
            const int d = digit( c );
            if( d < 0 ) return false;
            out = (out << 4) | unsigned( d );
        }
        return true;
    }

    bool payload( const std::string& s, std::vector<uint8_t>& out ) {
        if( s.size() > 510 || s.size() % 2 ) return false;
        for( size_t i = 0; i < s.size(); i += 2 ) {
            const int a = digit( s[i] ), b = digit( s[i+1] );
            if( a < 0 || b < 0 ) return false;
            out.push_back( uint8_t( a * 16 + b ) );
        }
        return true;
    }

    void hex( const uint8_t* data, size_t count ) {
        constexpr char digits[] = "0123456789ABCDEF";
        for( size_t i = 0; i < count; ++i )
            std::cout << digits[data[i] >> 4] << digits[data[i] & 15];
    }
}

bool radio_tx( uint8_t byte ) {
    if( !sending || wire.size() >= 550 ) return false;
    wire.push_back( byte );
    return true;
}

bool radio_rx( uint8_t& byte ) {
    if( cursor == wire.size() ) return false;
    byte = wire[cursor++];
    return true;
}

// The public station deliberately never enters synchronous ACK wait.
uint64_t radio_mac_now_ms() { return 0; }
bool radio_mac_rx_wait( uint8_t&, uint32_t ) { return false; }

int main( int argc, char** argv ) {
    if( argc < 3 ) return 2;
    uint64_t own;
    if( !address( argv[2], own ) || own == UINT64_MAX ) return 2;
    cyberspace::Mac mac( own );

    if( std::string( argv[1] ) == "encode" && argc == 5 ) {
        uint64_t dest;
        std::vector<uint8_t> data;
        if( !address( argv[3], dest ) || !payload( argv[4], data ) ) return 2;
        sending = true;
        const bool ok = dest == UINT64_MAX
            ? mac.broadcast( data.data(), data.size() )
            : mac.unicast( dest, data.data(), data.size(), false );
        if( !ok ) return 2;
        std::cout.write( reinterpret_cast<const char*>( wire.data() ), wire.size() );
        return std::cout ? 0 : 2;
    }

    if( std::string( argv[1] ) != "receive" || argc != 3 ) return 2;
    char c;
    while( std::cin.get( c ) ) {
        if( wire.size() == 550 ) return 2;
        wire.push_back( uint8_t( c ) );
    }
    if( !std::cin.eof() || wire.size() < 2 ||
        wire.front() != cyberspace::flag || wire.back() != cyberspace::flag ) return 2;

    // Reject malformed records and all ACK extensions before MAC delivery.
    // In particular, receiving a request must never cause a public reply.
    cyberspace::Decoder decoder;
    cyberspace::Frame frame;
    bool valid = false;
    for( size_t i = 0; i < wire.size(); ++i ) {
        if( i && i + 1 < wire.size() && wire[i] == cyberspace::flag ) return 2;
        valid = decoder.feed( wire[i], frame );
    }
    if( !valid || frame.control != cyberspace::Control::data ) return 2;
    if( !mac.receive( frame ) ) return 3;

    std::cout << "SOURCE=";
    hex( frame.source, 8 );
    std::cout << " DEST=";
    hex( frame.destination, 8 );
    std::cout << " PAYLOAD=";
    hex( frame.payload, frame.length );
    std::cout << '\n';
    return std::cout ? 0 : 2;
}
