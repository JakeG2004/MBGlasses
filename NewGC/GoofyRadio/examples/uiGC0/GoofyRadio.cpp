#include "GoofyRadio.h"

// Short address registers
static const uint8_t RXMCR = 0x00, PANIDL = 0x01, PANIDH = 0x02, SADRL = 0x03, SADRH = 0x04,
    RXFLUSH = 0x0D, PACON2 = 0x18, TXSTBL = 0x2E, INTSTAT = 0x31,
    INTCON = 0x32, RFCTL = 0x36, BBREG1 = 0x39, BBREG2 = 0x3A, BBREG6 = 0x3E, CCAEDTH = 0x3F;
// Long address registers
static const uint16_t RFCON0 = 0x200, RFCON1 = 0x201, RFCON2 = 0x202, RFCON6 = 0x206,
    RFCON7 = 0x207, RFCON8 = 0x208, SLPCON1 = 0x220, RXFIFO = 0x300;

static const uint8_t RXIF = 0x08;

// One chip-select transaction of n (2 or 3) bytes; returns the last byte read.
uint8_t GoofyRadio::xfer3(uint8_t a, uint8_t b, uint8_t c, uint8_t n) {
    SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_cs, LOW);
    SPI.transfer(a);
    uint8_t r = SPI.transfer(b);
    if (n == 3) r = SPI.transfer(c);
    digitalWrite(_cs, HIGH);
    SPI.endTransaction();
    return r;
}

bool GoofyRadio::begin(uint8_t rfChannel, uint16_t pan, uint16_t addr, bool promiscuous) {
    digitalWrite(_cs, HIGH);
    pinMode(_cs, OUTPUT);
    pinMode(_rst, OUTPUT);
    pinMode(_int, INPUT);
    SPI.begin();

    digitalWrite(_rst, LOW);
    delay(10);
    digitalWrite(_rst, HIGH);
    delay(20);

    writeShort(PACON2, 0x98);
    writeShort(TXSTBL, 0x95);
    writeLong(RFCON0, 0x03);
    writeLong(RFCON1, 0x01);
    writeLong(RFCON2, 0x80);
    writeLong(RFCON6, 0x90);
    writeLong(RFCON7, 0x80);
    writeLong(RFCON8, 0x10);
    writeLong(SLPCON1, 0x21);
    writeShort(BBREG2, 0x80);
    writeShort(CCAEDTH, 0x60);
    writeShort(BBREG6, 0x40);

    writeShort(PANIDL, pan & 0xFF);
    writeShort(PANIDH, pan >> 8);
    writeShort(SADRL, addr & 0xFF);
    writeShort(SADRH, addr >> 8);
    writeShort(RXMCR, promiscuous ? 0x01 : 0x00);
    writeShort(INTCON, (uint8_t)~RXIF);      // 0 = enabled; RX only

    writeLong(RFCON0, ((rfChannel - 11) << 4) | 0x03);
    writeShort(RFCTL, 0x04);
    writeShort(RFCTL, 0x00);
    delay(1);
    writeShort(RXFLUSH, 0x01);

    return readShort(PANIDL) == (pan & 0xFF) && readShort(PANIDH) == (pan >> 8);
}

bool GoofyRadio::poll(uint8_t index, Rgb &out) {
    if (digitalRead(_int) == HIGH) return false;     // INT is active low until INTSTAT is read
    if (!(readShort(INTSTAT) & RXIF)) return false;

    writeShort(BBREG1, 0x04);                        // hold off RX while reading the FIFO
    bool ok = false;

    uint8_t len = readLong(RXFIFO);                  // MAC header + payload + FCS
    uint8_t fc0 = readLong(RXFIFO + 1);
    uint8_t fc1 = readLong(RXFIFO + 2);

    if ((fc0 & 0x07) == 0x01 && !(fc0 & 0x08)) {     // unencrypted data frame
        uint8_t dst = (fc1 >> 2) & 3, src = (fc1 >> 6) & 3;
        uint8_t hdr = 3;                             // frame control + sequence
        if (dst) hdr += 2 + (dst == 3 ? 8 : 2);
        if (src) hdr += (src == 3 ? 8 : 2) + ((dst && (fc0 & 0x40)) ? 0 : 2);

        int payload = (int)len - hdr - 2;
        _lastLen = payload > 0 ? payload : 0;

        if (payload != FRAME_LEN) _badFrames++;       // diagnostic only, not a reason to drop

        // Same as the old sketch: use any frame long enough to hold our 3 bytes.
        if (index < CHANNELS && payload >= (index + 1) * 3) {
            uint16_t p = RXFIFO + 1 + hdr + index * 3;
            out.r = readLong(p);
            out.g = readLong(p + 1);
            out.b = readLong(p + 2);
            ok = true;
        }
        Serial.println(payload);
    }

    writeShort(RXFLUSH, 0x01);
    writeShort(BBREG1, 0x00);
    return ok;
}
