// =============================================================================
//
// RADIO - NULL target
//
// File-backed byte transport for offline testing.
//
// =============================================================================

#include "radio_null.h"
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
int fd = -1;
off_t cursor = 0;

bool lock( int operation ) {
    int rc;
    do {
        rc = flock( fd, operation );
    } while( rc < 0 && errno == EINTR );
    return rc == 0;
}
struct Guard {
    bool held;
    explicit Guard( int operation ) : held( lock( operation ) ) {}
    ~Guard() {
        if( held ) flock( fd, LOCK_UN );
    }
};
}

void radio_null_shutdown() {
    if( fd >= 0 ) close( fd );
    fd = -1;
    cursor = 0;
}

bool radio_null_boot( const char* path ) {
    radio_null_shutdown();
    if( !path || !*path ) return false;
    fd = open( path, O_RDWR | O_CREAT | O_APPEND | O_CLOEXEC | O_NOFOLLOW, 0600 );
    if( fd < 0 ) return false;
    bool ok = false;
    {
        Guard guard( LOCK_SH );
        struct stat st {};
        if( guard.held && fstat( fd, &st ) == 0 && S_ISREG( st.st_mode ) ) {
            cursor = st.st_size;
            ok = true;
        }
    }
    if( !ok ) radio_null_shutdown();
    return ok;
}

bool radio_tx( uint8_t byte ) {
    if( fd < 0 ) return false;
    Guard guard( LOCK_EX );
    if( !guard.held ) return false;
    ssize_t n;
    do {
        n = write( fd, &byte, 1 );
    } while( n < 0 && errno == EINTR );
    return n == 1;
}

bool radio_rx( uint8_t& byte ) {
    if( fd < 0 ) return false;
    Guard guard( LOCK_SH );
    if( !guard.held ) return false;
    uint8_t value;
    ssize_t n;
    do {
        n = pread( fd, &value, 1, cursor );
    } while( n < 0 && errno == EINTR );
    if( n != 1 ) return false;
    byte = value;
    ++cursor;
    return true;
}

#include "../../mac_wait.h"
#include <chrono>
#include <thread>

uint64_t radio_mac_now_ms() {
    using namespace std::chrono;
    return uint64_t( duration_cast<milliseconds>( steady_clock::now().time_since_epoch() ).count() );
}
bool radio_mac_rx_wait( uint8_t& byte, uint32_t timeout_ms ) {
    const auto start = radio_mac_now_ms();
    do {
        if( radio_rx( byte ) ) return true;
        std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
    } while( radio_mac_now_ms() - start < timeout_ms );
    return false;
}
