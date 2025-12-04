#ifndef LASER_H
#define LASER_H

#include <Arduino.h>

class Laser {
public:
  // Constructor
  Laser(byte addr, byte requestToSendPin);

  // Public methods
  void setState(byte state);
  void setAddress(byte addr);
  uint32_t takeMeasurement();
  uint32_t takeAverageMeasurement(uint8_t numSamples = 10);
  uint16_t readStatus();

private:
  byte address;  // device address
  byte RTSpin;

  // Private helper methods
  uint8_t checksum(uint8_t *data, size_t length);
  byte buildAddressByte(bool read);
  void clearInput();
  bool readPacket(byte* buffer, size_t length, unsigned long timeout = 1250);
};

#endif
