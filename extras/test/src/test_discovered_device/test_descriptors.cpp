#include <catch2/catch_test_macros.hpp>
#include <cstring>
#include <string>
#include <vector>
#include "ATT.h"
#include "BLERemoteDevice.h"

namespace {
struct TestService : BLERemoteService {
  using BLERemoteService::BLERemoteService;
  using BLERemoteService::addCharacteristic;
};

class DescriptorPeer : public ATTClass {
public:
  uint8_t address[6] = {1, 2, 3, 4, 5, 6};
  std::vector<uint8_t> response;
  uint16_t firstStart = 0;
  uint16_t firstEnd = 0;
  BLERemoteCharacteristic* characteristic = nullptr;

  DescriptorPeer() {
    addConnection(1, 0, 0, address, 0, 0, 0, 0);
  }

  ~DescriptorPeer() override {
    removeConnection(1, 0);
  }

  bool discover() {
    return discoverAttributes(0, address, nullptr);
  }

private:
  bool exchangeMtu(uint16_t) override { return true; }

  bool discoverServices(uint16_t, BLERemoteDevice* device, const char*) override {
    const uint8_t uuid[] = {0x0f, 0x18};
    device->addService(new TestService(uuid, 2, 1, 6));
    return true;
  }

  bool discoverCharacteristics(uint16_t connection, BLERemoteDevice* device) override {
    const uint8_t uuid[] = {0x19, 0x2a};
    characteristic = new BLERemoteCharacteristic(uuid, 2, connection, 2, 0x10, 3);
    static_cast<TestService*>(device->service(0))->addCharacteristic(characteristic);
    static_cast<TestService*>(device->service(0))->addCharacteristic(new BLERemoteCharacteristic(uuid, 2, connection, 5, 2, 6));
    return true;
  }

  int findInfoReq(uint16_t, uint16_t start, uint16_t end, uint8_t* buffer) override {
    if (!firstStart) {
      firstStart = start;
      firstEnd = end;
      std::memcpy(buffer, response.data(), response.size());
      return response.size();
    }
    // ATT Error Response to Find Information: Attribute Not Found.
    const uint8_t error[] = {0x01, 0x04, uint8_t(start), uint8_t(start >> 8), 0x0a};
    std::memcpy(buffer, error, sizeof(error));
    return sizeof(error);
  }
};
}

TEST_CASE("Descriptor discovery stops before the next declaration", "[descriptors]") {
  DescriptorPeer peer;
  peer.response = {0x05, 0x01, 4, 0, 0x02, 0x29};
  REQUIRE(peer.discover());
  CHECK(peer.firstStart == 4);
  CHECK(peer.firstEnd == 4);
  REQUIRE(peer.characteristic->descriptorCount() == 1);
  CHECK(std::string(peer.characteristic->descriptor(0)->uuid()) == "2902");
}

TEST_CASE("Find Information format 2 yields one complete 128-bit UUID", "[descriptors]") {
  DescriptorPeer peer;
  peer.response = {0x05, 0x02, 4, 0, 0, 1, 2, 3, 4, 5, 6, 7,
                   8, 9, 10, 11, 12, 13, 14, 15};
  REQUIRE(peer.discover());
  REQUIRE(peer.characteristic->descriptorCount() == 1);
  CHECK(std::string(peer.characteristic->descriptor(0)->uuid()) ==
        "0f0e0d0c-0b0a-0908-0706-050403020100");
}

TEST_CASE("Descriptor discovery rejects unsupported formats", "[descriptors]") {
  DescriptorPeer peer;
  peer.response = {0x05, 0x03, 4, 0, 0x02, 0x29};
  CHECK_FALSE(peer.discover());
  CHECK(peer.characteristic->descriptorCount() == 0);
}
