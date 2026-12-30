#pragma once

#include <dcc/dcc.hpp>

struct Decoder : dcc::rx::Base {
  friend dcc::rx::Base;

  Decoder();

private:
  // Set direction (1 forward, 0 backward)
  void direction(uint16_t addr, bool dir);

  // Set speed [-1, 255]
  void speed(uint16_t addr, int32_t speed);

  // Set function inputs
  void function(uint16_t addr, uint32_t mask, uint32_t state);

  // Set binary state
  void binaryState(uint16_t addr, uint16_t bin_addr, bool state);

  // Set analog function
  void analogFunction(uint16_t addr, uint8_t output, uint8_t value);

  // Enter or exit service mode
  void serviceModeHook(bool service_mode);

  // Generate current pulse as service ACK
  void serviceAck();

  // Transmit BiDi
  void transmitBiDi(std::span<uint8_t const> bytes);

  // Read CV bit
  bool readCv(uint32_t cv_addr, bool bit, uint32_t pos);

  // Read CV
  uint8_t readCv(uint32_t cv_addr, uint8_t byte = 0u);

  // Read CVs
  std::array<uint8_t, 4uz> readCvs(uint32_t cv_addr);

  // Write CV bit
  bool writeCv(uint32_t cv_addr, bool bit, uint32_t pos);

  // Write CV
  uint8_t writeCv(uint32_t cv_addr, uint8_t byte);

  // Write CVs
  std::array<uint8_t, 4uz> writeCvs(uint32_t cv_addr,
                                    std::span<uint8_t const> bytes);

  std::array<uint8_t, 1024uz> _cvs{};
};
