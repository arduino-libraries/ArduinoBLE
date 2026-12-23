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

#include <catch2/catch_test_macros.hpp>

#include "BLECharacteristic.h"
#include "BLEProperty.h"
#include "BLEService.h"
#include "GATT.h"
#include "HCI.h"
#include "HCIScriptedTransport.h"
#include "btct.h"

static const uint16_t CONNECTION = 0x0040;

// FIPS-197 appendix C.1. HCI sends the result least significant byte first.
static uint8_t aesKey[16] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
static uint8_t aesInput[16] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff };
static const Bytes aesResult = { 0x69, 0xc4, 0xe0, 0xd8, 0x6a, 0x7b, 0x04, 0x30, 0xd8, 0xcd, 0xb7, 0x80, 0x70, 0xb4, 0xc5, 0x5a };

static Bytes reversed(const Bytes& bytes)
{
  return Bytes(bytes.rbegin(), bytes.rend());
}

static Bytes encrypt()
{
  uint8_t status;
  uint8_t result[16];

  REQUIRE(HCI.leEncrypt(aesKey, aesInput, &status, result) == 1);
  return Bytes(result, result + sizeof(result));
}

static void completedPacketFollows()
{
  HCIScriptedTransport.queueCompletedPacket(CONNECTION);
}

TEST_CASE("Command results are not changed by the packets that follow them", "[ArduinoBLE::HCI]")
{
  HCIScriptedTransport.reset();
  HCIScriptedTransport.commandReply = [](uint16_t) { return reversed(aesResult); };

  WHEN("Nothing follows")
  {
    REQUIRE(encrypt() == aesResult);
  }

  WHEN("A Number Of Completed Packets event follows")
  {
    HCIScriptedTransport.afterCommand = completedPacketFollows;
    REQUIRE(encrypt() == aesResult);
  }

  WHEN("An ACL data packet follows")
  {
    HCIScriptedTransport.afterCommand = []() {
      // 20 byte notification from a peer that is not connected, ignored by the library
      HCIScriptedTransport.queue({ 0x02, (uint8_t)CONNECTION, 0x20, 0x18, 0x00, 0x14, 0x00, 0x04, 0x00, 0x1b });
      HCIScriptedTransport.queue(Bytes(19, 0xee));
    };
    REQUIRE(encrypt() == aesResult);
  }
}

TEST_CASE("The pairing MAC is not changed by a Number Of Completed Packets event", "[ArduinoBLE::HCI]")
{
  // RFC 4493 example 2, needs two AES operations
  uint8_t key[16] = { 0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6, 0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c };
  uint8_t message[16] = { 0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96, 0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a };
  const Bytes subkey = { 0x7d, 0xf7, 0x6b, 0x0c, 0x1a, 0xb8, 0x99, 0xb3, 0x3e, 0x42, 0xf0, 0x47, 0xb9, 0x1b, 0x54, 0x6f };
  const Bytes expected = { 0x07, 0x0a, 0x16, 0xb4, 0x6b, 0x4d, 0x41, 0x44, 0xf7, 0x9b, 0xdd, 0x9d, 0xd0, 0x4a, 0x28, 0x7c };
  uint8_t mac[16];
  int commands = 0;

  HCIScriptedTransport.reset();
  HCIScriptedTransport.commandReply = [&](uint16_t) { return reversed(commands++ == 0 ? subkey : expected); };
  HCIScriptedTransport.afterCommand = completedPacketFollows;

  btct.AES_CMAC(key, message, sizeof(message), mac);

  REQUIRE(commands == 2);
  REQUIRE(Bytes(mac, mac + sizeof(mac)) == expected);
}

TEST_CASE("Address, random number and RSSI are read correctly when another event follows", "[ArduinoBLE::HCI]")
{
  HCIScriptedTransport.reset();
  HCIScriptedTransport.afterCommand = completedPacketFollows;

  uint8_t address[6];
  HCIScriptedTransport.commandReply = [](uint16_t) { return Bytes{ 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6 }; };
  REQUIRE(HCI.readBdAddr(address) == 0);
  REQUIRE(Bytes(address, address + 6) == Bytes{ 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6 });

  uint8_t random[8];
  HCIScriptedTransport.commandReply = [](uint16_t) { return Bytes{ 1, 2, 3, 4, 5, 6, 7, 8 }; };
  REQUIRE(HCI.leRand(random) == 0);
  REQUIRE(Bytes(random, random + 8) == Bytes{ 1, 2, 3, 4, 5, 6, 7, 8 });

  HCIScriptedTransport.commandReply = [](uint16_t) { return Bytes{ (uint8_t)CONNECTION, 0x00, 0xc4 }; };
  REQUIRE(HCI.readRssi(CONNECTION) == -60);
}

TEST_CASE("Command results of unexpected size do not damage other data", "[ArduinoBLE::HCI]")
{
  // Never deleted, like the global objects of a sketch. The value gets handle 3.
  static BLEService* service = new BLEService("180A");
  static BLECharacteristic* characteristic = new BLECharacteristic("2A00", BLEWriteWithoutResponse, 20);
  service->addCharacteristic(*characteristic);
  GATT.addService(*service);

  HCIScriptedTransport.reset();
  // LE Connection Complete
  HCIScriptedTransport.queueEvent(0x3e, { 0x01, 0x00, (uint8_t)CONNECTION, 0x00, 0x01, 0x00, 1, 2, 3, 4, 5, 6,
                                          0x18, 0x00, 0x00, 0x00, 0x48, 0x00, 0x00 });

  const Bytes noStatus = { 0x01, 0x00, 0x00 };
  const Bytes tooLong(68, 0xee);

  for (const Bytes& commandComplete : { noStatus, tooLong }) {
    CAPTURE(commandComplete.size());
    characteristic->writeValue("old");

    // The library stores the first half of this write until the second half arrives.
    HCIScriptedTransport.queue({ 0x02, (uint8_t)CONNECTION, 0x20, 0x08, 0x00, 0x08, 0x00, 0x04, 0x00, 0x52, 0x03, 0x00, 'h' });
    HCIScriptedTransport.queueEvent(0x0e, commandComplete);
    HCIScriptedTransport.queue({ 0x02, (uint8_t)CONNECTION, 0x10, 0x04, 0x00, 'e', 'l', 'l', 'o' });
    HCI.poll();

    CHECK(Bytes(characteristic->value(), characteristic->value() + characteristic->valueLength()) == Bytes{ 'h', 'e', 'l', 'l', 'o' });
  }
}
