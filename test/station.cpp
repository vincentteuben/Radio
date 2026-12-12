// =============================================================================
//
// RADIO - Test station
//
// Interactive station for local byte transport tests.
//
// =============================================================================

#include "radio_null.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <cctype>

int main( int argc, char** argv ) {
    if( argc != 2 || !radio_null_boot( argv[1] ) ) return 1;
    std::cout << "ONLINE" << std::endl;
    std::string command;
    while( std::getline( std::cin, command ) ) {
        if( command == "QUIT" ) break;
        if( command == "RX" ) {
            uint8_t byte = 0xAA;
            if( radio_rx( byte ) ) {
                std::cout << "RX " << std::uppercase << std::hex << std::setw( 2 )
                          << std::setfill( '0' ) << unsigned( byte ) << std::endl;
            } else {
                std::cout << (byte == 0xAA ? "NO DATA" : "ERROR") << std::endl;
            }
        } else if( command.size() == 5 && command.substr( 0, 3 ) == "TX " &&
                   std::isxdigit( static_cast<unsigned char>( command[3] ) ) &&
                   std::isxdigit( static_cast<unsigned char>( command[4] ) ) ) {
            auto byte = static_cast<uint8_t>( std::stoul( command.substr( 3 ), nullptr, 16 ) );
            std::cout << (radio_tx( byte ) ? "TX OK" : "TX FAIL") << std::endl;
        } else std::cout << "INVALID" << std::endl;
    }
    radio_null_shutdown();
}
