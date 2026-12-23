/*
  This file is part of the ArduinoBLE library.
  Copyright (c) 2018 Arduino SA. All rights reserved.

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
*/

#include "HCIScriptedTransport.h"

HCIScriptedTransportClass HCIScriptedTransport;
HCITransportInterface& HCITransport = HCIScriptedTransport;

int HCIScriptedTransportClass::read()
{
  if (_rx.empty()) {
    return -1;
  }

  int b = _rx.front();
  _rx.pop_front();
  return b;
}

size_t HCIScriptedTransportClass::write(const uint8_t* data, size_t length)
{
  if (data[0] == 0x01) {
    // command, answer it
    uint16_t opcode = data[1] | (data[2] << 8);
    Bytes parameters = { 0x01, data[1], data[2], 0x00 };

    if (commandReply) {
      Bytes reply = commandReply(opcode);
      parameters.insert(parameters.end(), reply.begin(), reply.end());
    }
    queueEvent(0x0e, parameters);

    if (afterCommand) {
      afterCommand();
    }
  }

  return length;
}

void HCIScriptedTransportClass::reset()
{
  _rx.clear();
  commandReply = nullptr;
  afterCommand = nullptr;
}

void HCIScriptedTransportClass::queue(const Bytes& packet)
{
  _rx.insert(_rx.end(), packet.begin(), packet.end());
}

void HCIScriptedTransportClass::queueEvent(uint8_t code, const Bytes& parameters)
{
  queue({ 0x04, code, (uint8_t)parameters.size() });
  queue(parameters);
}

void HCIScriptedTransportClass::queueCompletedPacket(uint16_t connectionHandle)
{
  queueEvent(0x13, { 0x01, (uint8_t)connectionHandle, (uint8_t)(connectionHandle >> 8), 0x01, 0x00 });
}
