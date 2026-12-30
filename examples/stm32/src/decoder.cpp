#include "decoder.hpp"
#include <climits>
#include <cstdio>
#include "bsp.h"

void Decoder::direction(uint16_t, bool) {}

void Decoder::speed(uint16_t, int32_t speed) {
  if (speed) {
    printf("\nDecoder: accelerate to speed step %ld\n", speed);
    bsp_write_green_led(true);
  } else {
    printf("Decoder: stop\n");
    bsp_write_green_led(false);
  }
}

void Decoder::function(uint16_t, uint32_t mask, uint32_t state) {
  if (!(mask & 0b0'1000u)) return;
  else if (state & 0b0'1000u) {
    printf("Decoder: set function F3\n");
    bsp_write_yellow_led(true);
  } else {
    printf("Decoder: clear function F3\n");
    bsp_write_yellow_led(false);
  }
}

void Decoder::binaryState(uint16_t, uint16_t, bool) {}

void Decoder::analogFunction(uint16_t, uint8_t, uint8_t) {}

void Decoder::serviceModeHook(bool) {}

void Decoder::serviceAck() {}

void Decoder::transmitBiDi(std::span<uint8_t const>) {}

bool Decoder::readCv(uint32_t, bool, uint32_t) { return false; }

uint8_t Decoder::readCv(uint32_t cv_addr, uint8_t) {
  if (cv_addr >= size(_cvs)) return 0u;
  return _cvs[cv_addr];
}

std::array<uint8_t, 4uz> Decoder::readCvs(uint32_t cv_addr) {
  return {
    cv_addr + 0uz < size(_cvs) ? _cvs[cv_addr + 0uz] : static_cast<uint8_t>(0u),
    cv_addr + 1uz < size(_cvs) ? _cvs[cv_addr + 1uz] : static_cast<uint8_t>(0u),
    cv_addr + 2uz < size(_cvs) ? _cvs[cv_addr + 2uz] : static_cast<uint8_t>(0u),
    cv_addr + 3uz < size(_cvs) ? _cvs[cv_addr + 3uz] : static_cast<uint8_t>(0u),
  };
}

bool Decoder::writeCv(uint32_t, bool, uint32_t) { return false; }

uint8_t Decoder::writeCv(uint32_t cv_addr, uint8_t byte) {
  if (cv_addr >= size(_cvs)) return 0u;
  return _cvs[cv_addr] = byte;
}

std::array<uint8_t, 4uz> Decoder::writeCvs(uint32_t cv_addr,
                                           std::span<uint8_t const> bytes) {
  for (auto i{0uz}; i < size(bytes); ++i)
    if (cv_addr + i < size(_cvs)) _cvs[cv_addr + i] = bytes[i];
  return readCvs(cv_addr);
}

Decoder decoder;

extern "C" void TIMER_IRQ_HANDLER() {
  auto const ccr{bsp_decoder_irq()};
  decoder.receive(ccr);
}

int main() {
  bsp_init_decoder();
  decoder.init();

  printf("\n\nBoot\n");
  for (;;) {
    decoder.execute();
    bsp_delay(5u);
  }
}
