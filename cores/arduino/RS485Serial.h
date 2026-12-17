#ifndef RS485SERIAL_H
#define RS485SERIAL_H

#include "HardwareSerial.h"

/* A HardwareSerial that drives the RS485 bus only while sending, so a sketch
 * never touches the direction pin. When that pin is the USART's DE pin (PD4 =
 * USART2_DE on this board) the USART switches it itself, as in the fixture
 * firmware, and write() returns as soon as the bytes are queued. Otherwise
 * every write raises the pin, waits until the last byte has left (TC) and
 * drops it again. */
class RS485Serial : public HardwareSerial {
  public:
    RS485Serial(uint32_t rx, uint32_t tx, uint32_t dir);
    void begin(unsigned long baud)
    {
      begin(baud, SERIAL_8N1);
    }
    void begin(unsigned long baud, byte config);
    size_t write(uint8_t c) override;
    size_t write(const uint8_t *buffer, size_t size) override;
    using HardwareSerial::write;

  private:
    bool useHardwareDE();
    uint32_t _dir;
    bool _sending;
    bool _hw_de;
};

#endif
