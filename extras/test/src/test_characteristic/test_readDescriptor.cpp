// SPDX-License-Identifier: LGPL-2.1-or-later
#include <algorithm>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include "Arduino.h"
#include "BLECharacteristic.h"
#include "BLEProperty.h"
#include "BLEDescriptor.h"
#include "BLEService.h"
#include "utility/ATT.h"
#include "utility/GATT.h"
#include "utility/HCI.h"

namespace {
using Bytes = std::vector<uint8_t>;
class RecordingHCI : public HCIClass {
public:
  Bytes response;
  int sendAclPkt(uint16_t, uint8_t, uint8_t length, void *data) override {
    const uint8_t *first = static_cast<const uint8_t *>(data);
    response.assign(first, first + length);
    return 0;
  }
} radio;

struct Connection {
  static constexpr uint16_t handle = 1;
  Connection() {
    uint8_t address[6] = {};
    ATT.addConnection(handle, 0, 0, address, 0, 0, 0, 0);
  }
  ~Connection() {
    ATT.removeConnection(handle, 0);
    GATT.end();
  }
  Bytes exchange(Bytes request) {
    radio.response.clear();
    ATT.handleData(handle, request.size(), request.data());
    return radio.response;
  }
};
}

HCIClass& HCI = radio;

TEST_CASE("Read a descriptor through the last byte and past its end", "[descriptor]") {
  for (size_t size : {0, 21, 22, 23, 44, 45, 257}) {
    CAPTURE(size);
    Bytes data(size);
    for (size_t i = 0; i < size; ++i) data[i] = uint8_t(0x41 + i % 26);
    BLEService service("180a");
    BLECharacteristic characteristic("2a29", BLERead, 1);
    BLEDescriptor descriptor("2901", size ? data.data() : nullptr, size);
    characteristic.addDescriptor(descriptor);
    service.addCharacteristic(characteristic);
    GATT.addService(service);
    Connection peer;
    // In this isolated table: service (1), declaration (2), value (3), descriptor (4).
    const uint8_t lo = 4, hi = 0;
    Bytes expected = {0x0b};  // Read Response, at the default ATT MTU of 23
    expected.insert(expected.end(), data.begin(), data.begin() + std::min(size, size_t(22)));
    CHECK(peer.exchange({0x0a, lo, hi}) == expected);
    // Each Read Blob response includes at most MTU - 1 data bytes.
    for (size_t offset = 0; offset <= size; ++offset) {
      CAPTURE(offset);
      Bytes chunk = {0x0d};
      chunk.insert(chunk.end(), data.begin() + offset,
                   data.begin() + std::min(size, offset + 22));
      CHECK(peer.exchange({0x0c, lo, hi, uint8_t(offset), uint8_t(offset >> 8)}) == chunk);
    }
    // Strictly beyond the end remains Invalid Offset.
    const Bytes invalid = {0x01, 0x0c, lo, hi, 0x07};
    CHECK(peer.exchange({0x0c, lo, hi, uint8_t(size + 1), uint8_t((size + 1) >> 8)}) == invalid);
  }
}
