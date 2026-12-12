// =============================================================================
//
// RADIO - Hello World
//
// One broadcast frame over LocalLink.
//
// =============================================================================

#include "frame.h"
#include <cstdio>
#include <cstring>
int main() {
    cyberspace::Frame f;
    memset( f.destination, 0xFF, sizeof( f.destination ) );
    f.length = 12;
    memcpy( f.payload, "Hello World!", f.length );
    // Exactly one frame, no retries. This executable is LocalLink-only.
    if( !cyberspace::send( f ) ) {
        fputs( "LOCAL TX FAILED\n", stderr );
        return 1;
    }
    fputs( "LOCAL TX: one Hello World! frame\n", stderr );
}
