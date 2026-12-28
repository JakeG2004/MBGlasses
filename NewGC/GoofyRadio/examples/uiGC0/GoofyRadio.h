#ifndef GOOFY_RADIO_H
#define GOOFY_RADIO_H

#include <Arduino.h>
#include <SPI.h>

class GoofyRadio {
public:
    static const uint8_t CHANNELS = 32;

    GoofyRadio(uint8_t pinReset, uint8_t pinCs, uint8_t pinInt, uint8_t bytesPerChannel)
        : _rst(pinReset), _cs(pinCs), _int(pinInt), _size(bytesPerChannel),
          _badFrames(0), _lastLen(0) {}

    bool begin(uint8_t rfChannel, uint16_t pan, uint16_t addr, bool promiscuous = false);
    bool poll(uint8_t index, uint8_t *out);

    uint16_t badFrames() const { return _badFrames; }
    uint8_t  lastPayloadLength() const { return _lastLen; }

private:
    uint8_t _rst, _cs, _int, _size;
    uint16_t _badFrames;
    uint8_t _lastLen;

    uint8_t xfer3(uint8_t a, uint8_t b, uint8_t c, uint8_t n);
    uint8_t readShort(uint8_t reg)              { return xfer3(reg << 1, 0, 0, 2); }
    void    writeShort(uint8_t reg, uint8_t v)  { xfer3((reg << 1) | 1, v, 0, 2); }
    uint8_t readLong(uint16_t reg)              { return xfer3(0x80 | (reg >> 3), reg << 5, 0, 3); }
    void    writeLong(uint16_t reg, uint8_t v)  { xfer3(0x80 | (reg >> 3), (reg << 5) | 0x10, v, 3); }
};
#endif