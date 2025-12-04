#include "laser.h"
#define HEADER 0xCC

Laser lasers[] = {
  Laser(0x00, 2),
  Laser(0x01, 3)
};
const size_t NUM_LASERS = sizeof(lasers) / sizeof(lasers[0]);
struct CommandPacket {
  uint8_t header;
  uint8_t target;
  uint8_t opcode;
  uint8_t argument;
  uint8_t checksum;
};

bool readPacket(CommandPacket &p) {
  if(Serial.available() < sizeof(CommandPacket)) return false;
  Serial.readBytes((char*)&p, sizeof(CommandPacket));

  if (p.header != HEADER) return false;

  uint8_t checksum = p.target ^ p.opcode ^ p.argument; 
  if(checksum != p.checksum) return false;

  return true;
}

void processPacket(const CommandPacket &p) {
  if (p.target >= NUM_LASERS) return;
  Laser &laser = lasers[p.target];
  switch (p.opcode) {
    case 0x00: Serial.println(laser.takeMeasurement()); break;
    case 0x01: Serial.println(laser.takeAverageMeasurement()); break;
    case 0x10: laser.setState(0); break;
    case 0x11: laser.setState(1); break;
    default:
      Serial.println("Unknown opcode!");
      break;
  }
}

void setup() 
{
  Serial.begin(9600);
  while(!Serial);
  Serial1.begin(115200);
  Serial.println("Here goes nothing");
  Serial.println("Should be on?");
  delay(600);
  /*
  lasers[0].setState(1);
  if (lasers[0].readStatus() != (uint16_t) -1)
  {
    Serial.println("0x00 Has responded!");
  }
  lasers[0].setState(0);

  lasers[1].setState(1);
  if (lasers[1].readStatus() != (uint16_t) -1)
  {
    Serial.println("0x01 Has responded!");
  }
  lasers[1].setState(0);
  */
}

void loop() 
{
  CommandPacket p;
  if (readPacket(p)) {
    processPacket(p);
  }
}
