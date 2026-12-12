// =============================================================================
//
// RADIO - historical GitHub byte target
//
// Explicit byte operations over a validated channel log.
//
// =============================================================================

#include "radio_github.h"

namespace {
radio_github::Host* host = nullptr;
size_t cursor = 0;
constexpr uint64_t gap = 8;

bool valid( const radio_github::Channel& c ) {
    if( c.count > radio_github::capacity || c.blob_sha.empty() ) return false;
    for( size_t i = 0; i < c.count; ++i ) {
        const auto& t = c.transmissions[i];
        if( t.sequence != i + 1 || t.unix_seconds == 0 ) return false;
        if( i && (t.unix_seconds < c.transmissions[i-1].unix_seconds ||
                  t.unix_seconds - c.transmissions[i-1].unix_seconds < gap) ) return false;
    }
    return true;
}
}

bool radio_github::boot( Host& h ) {
    host = nullptr;
    Channel c;
    if( !h.read( c ) || !valid( c ) ) return false;
    cursor = c.count;
    host = &h;
    return true;
}

bool radio_tx( uint8_t byte ) {
    radio_github::Channel c;
    uint64_t now = 0;
    if( !host || !host->read( c ) || !valid( c ) || c.count < cursor ||
        c.count >= radio_github::capacity || !host->utc_now( now ) || !now ) return false;
    if( c.count ) {
        const auto last = c.transmissions[c.count-1].unix_seconds;
        if( now < last || now - last < gap ) return false;
    }
    c.transmissions[c.count] = {static_cast<uint32_t>( c.count + 1 ), now, byte};
    ++c.count;
    return host->write( c );
}

bool radio_rx( uint8_t& byte ) {
    radio_github::Channel c;
    if( !host || !host->read( c ) || !valid( c ) || cursor >= c.count ) return false;
    byte = c.transmissions[cursor++].byte;
    return true;
}
