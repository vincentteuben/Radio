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
