// =============================================================================
// RADIO - ESP32-S3 playground / first RF frame
// One explicitly requested transmission. No public Cybernet transport.
// =============================================================================

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "../../../src/frame.h"

namespace {

constexpr uint8_t channel = 1;
constexpr size_t wire_size = 33;
constexpr uint8_t broadcast_peer[6] = { 255, 255, 255, 255, 255, 255 };

struct Packet {
    uint8_t bytes[wire_size];
};

Packet outgoing{};
size_t used = 0;
QueueHandle_t incoming = nullptr;
bool ready = false, attempted = false;

void print_wire( const char* label, const Packet& packet ) {
    Serial.print( label );
    for( auto byte : packet.bytes ) Serial.printf( " %02X", unsigned( byte ) );
    Serial.println();
}

// Wi-Fi task: copy only, never decode or print here.
void on_receive( const uint8_t*, const uint8_t* data, int length ) {
    if( !incoming || !data || length != int( wire_size ) ) return;
    Packet packet{};
    memcpy( packet.bytes, data, wire_size );
    xQueueSend( incoming, &packet, 0 );
}

bool check( esp_err_t result, const char* operation ) {
    if( result == ESP_OK ) return true;
    Serial.printf( "ERROR %s: %s\n", operation, esp_err_to_name( result ) );
    return false;
}

bool start_radio() {
    incoming = xQueueCreate( 4, sizeof( Packet ) );
    if( !incoming || !WiFi.mode( WIFI_STA ) ) return false;
    WiFi.disconnect();
    if( !check( esp_wifi_set_channel( channel, WIFI_SECOND_CHAN_NONE ), "channel" ) ) return false;
    if( !check( esp_now_init(), "esp-now init" ) ) return false;
    if( !check( esp_now_register_recv_cb( on_receive ), "RX callback" ) ) return false;

    esp_now_peer_info_t peer{};
    memcpy( peer.peer_addr, broadcast_peer, sizeof( peer.peer_addr ) );
    peer.channel = channel;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;
    return check( esp_now_add_peer( &peer ), "peer" );
}

void transmit_once() {
    attempted = true;
    used = 0;

    // The existing Radio codec, not a hardcoded wire image.
    cyberspace::Frame frame{};
    memset( frame.destination, 0xFF, sizeof( frame.destination ) );
    constexpr char payload[] = "Hello World!";
    frame.length = sizeof( payload ) - 1;
    memcpy( frame.payload, payload, frame.length );

    if( !cyberspace::send( frame ) || used != wire_size ) {
        Serial.println( "ERROR encode" );
        return;
    }

    print_wire( "TX", outgoing );
    if( check( esp_now_send( broadcast_peer, outgoing.bytes, used ), "TX submit" ) )
        Serial.println( "TX submitted; receiver evidence required" );
}

void inspect( const Packet& packet ) {
    print_wire( "RX", packet );
    cyberspace::Decoder decoder;
    cyberspace::Frame frame{};
    unsigned decoded = 0;
    for( auto byte : packet.bytes )
        if( decoder.feed( byte, frame ) ) ++decoded;

    constexpr char payload[] = "Hello World!";
    bool valid = decoded == 1 && frame.control == cyberspace::Control::data &&
                 frame.length == sizeof( payload ) - 1 &&
                 memcmp( frame.payload, payload, sizeof( payload ) - 1 ) == 0;
    for( auto byte : frame.source ) valid = valid && byte == 0;
    for( auto byte : frame.destination ) valid = valid && byte == 0xFF;
    Serial.println( valid ? "RX codec PASS; independent judge required" : "RX codec FAIL" );
}

} // namespace

// Experimental staging adapter: true means buffered, not RF delivery.
// This is deliberately not a production implementation of radio.h.
bool radio_tx( uint8_t byte ) {
    if( used == wire_size ) return false;
    outgoing.bytes[used++] = byte;
    return true;
}

bool radio_rx( uint8_t& ) {
    return false; // RX datagrams are fed directly to the decoder.
}

void setup() {
    Serial.begin( 115200 );
    delay( 1500 );
    ready = start_radio();
    Serial.println( ready ? "READY RX; send lowercase t once to TX" : "ERROR radio init" );
}

void loop() {
    if( !ready ) {
        delay( 100 );
        return;
    }
    Packet packet{};
    while( xQueueReceive( incoming, &packet, 0 ) == pdTRUE ) inspect( packet );
    while( Serial.available() ) {
        if( Serial.read() == 't' && !attempted ) transmit_once();
    }
    delay( 1 );
}
