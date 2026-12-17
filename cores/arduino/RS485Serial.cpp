#include "Arduino.h"
#include "RS485Serial.h"
#include "PeripheralPins.h"

RS485Serial::RS485Serial(uint32_t rx, uint32_t tx, uint32_t dir)
  : HardwareSerial(rx, tx), _dir(dir), _sending(false), _hw_de(false)
{
}

/* Hands the direction pin to the USART as its DE output, the way the fixture
 * firmware drives this bus (OpenPLC_BootLoader TestCase/common/port_rs485.c):
 * DE high from the start bit of the first byte to the end of the last stop
 * bit, active high, no extra assertion or deassertion time, pulled down while
 * the USART is off. Only when the pin is that USART's DE/RTS pin (PD4 =
 * USART2_DE on this board); otherwise the pin is toggled around each write. */
bool RS485Serial::useHardwareDE()
{
  PinName p = digitalPinToPinName(_dir);
  USART_TypeDef *u = _serial.uart;
  if ((p == NC) || (u == NULL) || (pinmap_find_peripheral(p, PinMap_UART_RTS) != (void *)u)) {
    return false;
  }
  uint32_t fn = pinmap_find_function(p, PinMap_UART_RTS);

  u->CR1 &= ~USART_CR1_UE;
  u->CR1 &= ~(USART_CR1_DEAT | USART_CR1_DEDT);
  u->CR3 &= ~USART_CR3_DEP;
  u->CR3 |= USART_CR3_DEM;
  u->CR1 |= USART_CR1_UE;

  GPIO_InitTypeDef g = {};
  g.Pin = STM_GPIO_PIN(p);
  g.Mode = GPIO_MODE_AF_PP;
  g.Pull = GPIO_PULLDOWN;
  g.Speed = GPIO_SPEED_FREQ_HIGH;
  g.Alternate = STM_PIN_AFNUM(fn);
  HAL_GPIO_Init(set_GPIO_Port_Clock(STM_PORT(p)), &g);
  return true;
}

void RS485Serial::begin(unsigned long baud, byte config)
{
  pinMode(_dir, OUTPUT);
  digitalWrite(_dir, LOW);
  HardwareSerial::begin(baud, config);
  _hw_de = useHardwareDE();
}

size_t RS485Serial::write(uint8_t c)
{
  return write(&c, 1);
}

size_t RS485Serial::write(const uint8_t *buffer, size_t size)
{
  // The USART drives DE itself: nothing to wait for.
  if (_hw_de) {
    return HardwareSerial::write(buffer, size);
  }
  // HardwareSerial::write() calls write() again when the data wraps the ring
  // buffer; only the outermost call may touch the pin.
  if (_sending) {
    return HardwareSerial::write(buffer, size);
  }
  _sending = true;
  digitalWrite(_dir, HIGH);
  size_t n = HardwareSerial::write(buffer, size);
  flush();
  digitalWrite(_dir, LOW);
  _sending = false;
  return n;
}
