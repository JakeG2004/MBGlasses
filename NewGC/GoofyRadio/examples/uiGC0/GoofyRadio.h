// Receive-only MRF24J40 driver for MBGlasses LED nodes.
// Derived from Mrf24j40-arduino-library, (c) 2011 Karl Palsson, modified BSD / Apache.
//
// No ISR and no noInterrupts(): poll() from loop(), so SoftPWM's timer is never held off.
#ifndef GOOFY_RADIO_H
#define GOOFY_RADIO_H

#include <Arduino.h>
#include <SPI.h>

struct Rgb { uint8_t r, g, b; };

class GoofyRadio {
public:
    static const uint8_t  CHANNELS  = 32;
    static const uint8_t  FRAME_LEN = CHANNELS * 3 + 1;   // xbee.rs: 96 RGB + 0x00

    GoofyRadio(uint8_t pinReset, uint8_t pinCs, uint8_t pinInt)
        : _rst(pinReset), _cs(pinCs), _int(pinInt), _badFrames(0), _lastLen(0) {}

    // rfChannel is 802.15.4 11..26 (XBee CH), pan is XBee ID, addr is this node's 16-bit address.
    // Returns false if the chip doesn't answer on SPI.
    bool begin(uint8_t rfChannel, uint16_t pan, uint16_t addr, bool promiscuous = false);

    // Call every loop(). True when a new light frame for `index` (0..31) is in `out`.
    bool poll(uint8_t index, Rgb &out);

    uint16_t badFrames() const { return _badFrames; }   // data frames that were not 97 bytes
    uint8_t  lastPayloadLength() const { return _lastLen; }

private:
    uint8_t _rst, _cs, _int;
    uint16_t _badFrames;
    uint8_t _lastLen;

    uint8_t xfer3(uint8_t a, uint8_t b, uint8_t c, uint8_t n);
    uint8_t readShort(uint8_t reg)              { return xfer3(reg << 1, 0, 0, 2); }
    void    writeShort(uint8_t reg, uint8_t v)  { xfer3((reg << 1) | 1, v, 0, 2); }
    uint8_t readLong(uint16_t reg)              { return xfer3(0x80 | (reg >> 3), reg << 5, 0, 3); }
    void    writeLong(uint16_t reg, uint8_t v)  { xfer3(0x80 | (reg >> 3), (reg << 5) | 0x10, v, 3); }
};
#endif
