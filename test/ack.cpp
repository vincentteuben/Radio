// =============================================================================
//
// RADIO - deterministic ACK edge cases
//
// =============================================================================

#include "mac.h"
#include <cassert>
#include <cstdio>
#include <deque>
#include <vector>
using namespace cyberspace;
static std::vector<uint8_t> tx;
static std::deque<uint8_t> rx;
static uint64_t now = 0;
bool radio_tx( uint8_t b ) { tx.push_back( b ); return true; }
bool radio_rx( uint8_t& b ) {
    if( rx.empty() ) return false;
    b = rx.front(); rx.pop_front(); return true;
}
uint64_t radio_mac_now_ms() { return now; }
bool radio_mac_rx_wait( uint8_t& b, uint32_t timeout ) {
    if( radio_rx( b ) ) return true;
    now += timeout;
    return false;
}
static void inject( unsigned src, unsigned dst, Control type, uint32_t seq, bool corrupt = false ) {
    Frame f;
    f.source[7] = uint8_t( src );
    f.destination[7] = uint8_t( dst );
    f.control = type; f.sequence = seq;
    if( type != Control::ack ) { f.length = 1; f.payload[0] = 42; }
    assert( tx.empty() && send( f ) );
    if( corrupt ) tx[1] ^= 1;
    rx.insert( rx.end(), tx.begin(), tx.end() );
    tx.clear();
}
static unsigned count_frames() {
    Decoder d; Frame f; unsigned n = 0;
    for( auto b : tx ) if( d.feed( b, f ) ) ++n;
    tx.clear(); return n;
}
int main() {
    Mac mac( 1 ); Frame f;
    assert( !mac.unicast( UINT64_MAX, nullptr, 0 ) );
    assert( !mac.unicast( 1, nullptr, 0, true ) );
    assert( !mac.unicast( 2, nullptr, 1 ) );
    uint8_t too_big[256]{};
    assert( !mac.broadcast( too_big, sizeof( too_big ) ) && tx.empty() );
    inject( 3, 1, Control::ack, 1 );  // wrong peer
    inject( 2, 1, Control::ack, 2 );  // wrong sequence
    inject( 2, 3, Control::ack, 1 );  // wrong destination
    inject( 2, 1, Control::ack, 1, true ); // corrupt
    assert( !mac.unicast( 2, nullptr, 0, true ) && now == 1000 );
    assert( count_frames() == 1 ); // no retry
    inject( 3, 1, Control::request, 77 );
    inject( 2, 1, Control::ack, 2 );
    assert( mac.unicast( 2, nullptr, 0, true ) );
    assert( count_frames() == 2 ); // request and response to peer 3
    assert( mac.receive( f ) && f.payload[0] == 42 && f.source[7] == 3 );
    assert( !mac.receive( f ) && tx.empty() ); // ACK hidden
    inject( 2, 3, Control::request, 5 );
    assert( !mac.receive( f ) && tx.empty() );
    inject( 2, 1, Control::request, 6, true );
    assert( !mac.receive( f ) && tx.empty() );
    assert( mac.broadcast( nullptr, 0 ) && count_frames() == 1 );
    assert( mac.unicast( 2, too_big, 255 ) && count_frames() == 1 );
    puts( "PASS ACK: timeout, wrong peer/sequence/destination, corrupt ACK, no retry, queued RX, filtering, 255 bytes" );
}
