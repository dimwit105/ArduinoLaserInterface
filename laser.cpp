#include "laser.h"

Laser::Laser(byte addr, byte requestToSendPin)
{
  address = addr;
  RTSpin = requestToSendPin;
  pinMode(RTSpin, OUTPUT);
  digitalWrite(RTSpin, LOW);
}

//Private
uint8_t Laser::checksum(uint8_t *data, size_t length) {
  uint16_t sum = 0;

  for (size_t i = 1; i < length - 1; i++) {
    sum += data[i];
  }

  return sum & 0xFF;
}

byte Laser::buildAddressByte(bool read) {
  byte addr = (byte)(address & 0x7F); // copy stored address into local variable
  if (read) addr |= 0x80;             // set MSB on the copy if read==true
  //Serial.println(addr, HEX);
  return addr;
}

void Laser::clearInput() {
  while(Serial1.available()) {
    Serial1.read();
  }
}

bool Laser::readPacket(byte* buffer, size_t length, unsigned long timeout = 1250) {
  unsigned long start = millis();
  memset(buffer, 0, length);
  digitalWrite(RTSpin, HIGH);
  delayMicroseconds(15);

  bool ok = false;   // single exit path

  // 1. Wait for start byte (0xAA)
  while (millis() - start < timeout) {
    
    if (Serial1.available()) {
      byte b = Serial1.read();
      Serial.println(b, HEX);
      if (b == 0xAA || b == 0xEE) {
        buffer[0] = b;
        start = millis();
        break;
      }
    }
  }

  if (buffer[0] != 0xAA && buffer[0] != 0xEE) {
    Serial.println("Start byte not found");
    goto end;
  }

  // 2. Read remaining bytes
  {
    size_t index = 1;
    while (millis() - start < timeout && index < length) {
      if (Serial1.available()) {
        buffer[index++] = Serial1.read();
      }
    }

    if (index < length) {
      for (uint8_t i = 0; i < length; i++) {
        Serial.print(buffer[i], HEX);
        Serial.print(" ");
      }
      clearInput();
      Serial.println("Timeout waiting for full packet");
      goto end;
    }
  }

  // 3. Validate checksum
  {
    byte chk = buffer[length - 1];
    if (chk != checksum(buffer, length)) {
      for (uint8_t i = 0; i < length; i++) {
        Serial.print(buffer[i], HEX);
        Serial.print(" ");
      }
      clearInput();
      Serial.println("Checksum mismatch!");
      goto end;
    }
  }

  ok = true;

end:
  digitalWrite(RTSpin, LOW);
  return ok;
}

//Public
void Laser::setState(byte state)
{
  byte cmd_ld_on[9] = {0xAA, 0x00, 0x01, 0xBE, 0x00, 0x01, 0x00, 0x01, 0x00};
  cmd_ld_on[1] = buildAddressByte(false);
  cmd_ld_on[7] = state;
  cmd_ld_on[8] = checksum(cmd_ld_on, sizeof(cmd_ld_on));
  Serial1.write(cmd_ld_on, sizeof(cmd_ld_on));

  byte response[9];
  if(readPacket(response, sizeof(response)))
  {
    Serial.print(address);
    Serial.println(" Acknowledged STATE!");
  }
}

void Laser::setAddress(byte addr)
{
  if (addr < 0x7F)
  {
    byte cmd_chg_addr[9] = {0xAA, 0x00, 0x00, 0x10, 0x00, 0x01, 0x00, 0xFF, 0x00};
    cmd_chg_addr[1] = buildAddressByte(false);
    cmd_chg_addr[7] = addr;
    cmd_chg_addr[8] = checksum(cmd_chg_addr, sizeof(cmd_chg_addr));
    Serial1.write(cmd_chg_addr, sizeof(cmd_chg_addr));
    Serial1.flush();

    byte response[9];
    if(readPacket(response, sizeof(response)))
    {
      Serial.print(address, HEX);
      Serial.print(" succesfully changed to ");
      Serial.println(response[7] & 0x7F, HEX);
    }
    address = addr;
  }
}

uint32_t Laser::takeMeasurement()
{
  byte cmd_measure[9] = {0xAA, 0x00, 0x00, 0x20, 0x00, 0x01, 0x00, 0x00, 0x00};
  cmd_measure[1] = buildAddressByte(false);
  cmd_measure[8] = checksum(cmd_measure, sizeof(cmd_measure));
  Serial1.write(cmd_measure, sizeof(cmd_measure));

  byte response[13];
  if(!readPacket(response, sizeof(response)))
  {
    Serial.println("Timeout/Invalid Data on measurement");
    return -1;
  }
  uint32_t measurement = ((uint32_t)response[6] << 24) |
                        ((uint32_t)response[7] << 16) |
                        ((uint32_t)response[8] << 8)  |
                        ((uint32_t)response[9]);

  uint16_t quality = ((uint16_t)response[10] << 8) |
                    ((uint16_t)response[11]);
  Serial.print("Signal Quality (lower is better): ");
  Serial.println(quality);

  return measurement;
}

uint32_t Laser::takeAverageMeasurement(uint8_t numSamples = 10)
{
    while (true)
    {
        uint32_t sum = 0; // 32-bit is enough for 10 measurements up to 10000

        for (uint8_t i = 0; i < numSamples; i++)
        {
            uint32_t measurement = takeMeasurement();

            if (measurement == (uint32_t)-1)
            {
                Serial.println("Measurement failed. Retrying batch...");
                delay(100); // small delay before retry
                break;      // exit the for-loop to retry
            }

            sum += measurement;
        }
        if (sum > 0 && sum <= numSamples * 10000)
        {
            return sum / numSamples;
        }
    }
}

uint16_t Laser::readStatus()
{
  byte cmd_status[5] = {0xAA, 0x80, 0x00, 0x00, 0x80};
  cmd_status[1] = buildAddressByte(true);
  Serial1.write(cmd_status, sizeof(cmd_status));
  byte response[9];
  if(!readPacket(response, sizeof(response)), 75)
  {
    Serial.println("Timeout/Invalid Data on status!");
    return -1;
  }
  uint16_t status = ((uint16_t)response[6] << 8) |
                    ((uint16_t)response[7]);
  return status;
}