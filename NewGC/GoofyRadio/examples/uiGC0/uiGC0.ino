/*
 * uiGC0 - Goofy Controller 0
 * common cathode LEDs + MRF24J40
 *
 * Benjamin Jeffery, University of Idaho, 10/09/2015
 * Ported to GoofyRadio.
 */
#include <SoftPWM_timer.h>
#include <SoftPWM.h>
#include <SPI.h>
#include "GoofyRadio.h"

#define DS1 14
#define DS2 15
#define DS3 16
#define DS4 17
#define DS5 18
#define DS6 19
#define DS7 9
#define DS8 10

const uint8_t redPin = 3, greenPin = 4, bluePin = 5;
const uint8_t pin_reset = 6, pin_cs = 8, pin_interrupt = 2;

const uint8_t BYTES_PER_NODE = 3;
GoofyRadio radio(pin_reset, pin_cs, pin_interrupt, BYTES_PER_NODE);
uint8_t idVal;

uint8_t readID()
{
  const uint8_t pins[8] = {DS1, DS2, DS3, DS4, DS5, DS6, DS7, DS8};
  uint8_t id = 0;
  for (uint8_t i = 0; i < 8; i++)
  {
    pinMode(pins[i], INPUT_PULLUP);
    if (digitalRead(pins[i]) == LOW) 
      id |= (1 << i);
  }
  return id;
}

void setColor(uint8_t red, uint8_t green, uint8_t blue) {
  SoftPWMSet(redPin, red);
  SoftPWMSet(greenPin, green);
  analogWrite(bluePin, blue);
}

void setup() {
  Serial.begin(115200);

  idVal = readID();

  SoftPWMBegin();
  SoftPWMSet(redPin, 0);
  SoftPWMSet(greenPin, 0);
  SoftPWMSetFadeTime(redPin, 0, 0);
  SoftPWMSetFadeTime(greenPin, 0, 0);
  pinMode(bluePin, OUTPUT);
  setColor(0, 0, 0);

  // RF channel 12, PAN 2015, address 0x4202, promiscuous
  if (!radio.begin(12, 2015, 0x4202, true)) {
    Serial.println(F("MRF24J40 not responding"));
  }

  Serial.print(F("ready, id=")); Serial.println(idVal);
}

void loop() {
  uint8_t c[3];   // room for either size

  if (radio.poll(idVal, c)) {
    Serial.print(F("got ")); Serial.println(c[0]);
    if (BYTES_PER_NODE == 3) {
      setColor(c[0], c[1], c[2]);
    } else {      // 1 byte, RGB332
      setColor((c[0] >> 5) * 255 / 7, ((c[0] >> 2) & 7) * 255 / 7, (c[0] & 3) * 85);
    }
  }

  // static uint32_t last;
  // static uint16_t seenBad;
  // if (millis() - last >= 1000) {
  //   last = millis();
  //   if (radio.badFrames() != seenBad) {
  //     seenBad = radio.badFrames();
  //     Serial.print(F("bad frames ")); Serial.print(seenBad);
  //     Serial.print(F(", last payload ")); Serial.println(radio.lastPayloadLength());
  //   }
  // }
}
