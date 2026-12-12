// =============================================================================
//
// RADIO - LocalLink target
//
// Local pipe transport. No network connection.
//
//   stdin --> radio_rx()     radio_tx() --> stdout
//
// =============================================================================

#include "../../radio.h"
#include <cerrno>
#include <unistd.h>

// LocalLink is a pair of anonymous Linux pipes supplied by the local hub.
// One process per station. stdout is binary TX; stdin is blocking RX.
bool radio_tx( uint8_t byte ) {
#ifdef RADIO_RX_ONLY
    (void)byte;
    return false;
#else
    ssize_t n;
    do {
        n = write( STDOUT_FILENO, &byte, 1 );
    } while( n < 0 && errno == EINTR );
    return n == 1;
#endif
}
bool radio_rx( uint8_t& byte ) {
    uint8_t value;
    ssize_t n;
    do {
        n = read( STDIN_FILENO, &value, 1 );
    } while( n < 0 && errno == EINTR );
    if( n != 1 ) return false;
    byte = value;
    return true;
}

#include "../../mac_wait.h"
#include <chrono>
#include <poll.h>

uint64_t radio_mac_now_ms() {
    using namespace std::chrono;
    return uint64_t( duration_cast<milliseconds>( steady_clock::now().time_since_epoch() ).count() );
}
bool radio_mac_rx_wait( uint8_t& byte, uint32_t timeout_ms ) {
    const auto start = radio_mac_now_ms();
    while( radio_mac_now_ms() - start < timeout_ms ) {
        const auto elapsed = radio_mac_now_ms() - start;
        if( elapsed >= timeout_ms ) return false;
        pollfd input{STDIN_FILENO, POLLIN, 0};
        const auto ready = poll( &input, 1, int( timeout_ms - elapsed ) );
        if( ready > 0 ) return radio_rx( byte );
        if( ready == 0 || errno != EINTR ) return false;
    }
    return false;
}
