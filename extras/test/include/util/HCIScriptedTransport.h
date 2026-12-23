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

#pragma once

#include <deque>
#include <functional>
#include <vector>

#include "HCITransport.h"

typedef std::vector<uint8_t> Bytes;

// Plays the part of the Bluetooth controller. Every HCI command is answered with
// a Command Complete event, and tests can queue any other packet for the library.
class HCIScriptedTransportClass : public HCITransportInterface
{
public:
    int begin() { return 1; }
    void end() {}
    void wait(unsigned long /*timeout*/) {}
    int available() { return _rx.size(); }
    int peek() { return _rx.empty() ? -1 : _rx.front(); }
    int read();
    size_t write(const uint8_t* data, size_t length);

    void reset();
    void queue(const Bytes& packet);
    void queueEvent(uint8_t code, const Bytes& parameters);
    void queueCompletedPacket(uint16_t connectionHandle);

    // returns the parameters that follow the status byte of the Command Complete event
    std::function<Bytes(uint16_t opcode)> commandReply;
    // called right after a Command Complete event has been queued
    std::function<void()> afterCommand;

private:
    std::deque<uint8_t> _rx;
};

extern HCIScriptedTransportClass HCIScriptedTransport;
