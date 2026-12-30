#include "decoder.hpp"
#include <cli/cli.h>

// Make the prompt look nice again after output
#define PROMPTENDL                                                             \
  "\ndcc> ";                                                                   \
  std::cout << std::flush

Decoder::Decoder() {
  _cvs[29uz - 1uz] = 0b10u;              // Decoder configuration
  _cvs[1uz - 1uz] = 3u;                  // Primary address
  _cvs[8uz - 1uz] = DCC_MANUFACTURER_ID; // Manufacturer ID
}

void Decoder::direction(uint16_t addr, bool dir) {
  cli::Cli::cout() << "Address " << addr << ": set direction "
                   << (dir ? "forward" : "backward") << PROMPTENDL;
}

void Decoder::speed(uint16_t addr, int32_t speed) {
  cli::Cli::cout() << "Address " << addr << ": set speed " << speed
                   << PROMPTENDL;
}

void Decoder::function(uint16_t addr, uint32_t mask, uint32_t state) {
  auto const f_high{std::bit_width(mask) - 1};
  auto const f_low{std::countr_zero(mask)};
  cli::Cli::cout() << "Address " << addr << ": f" << f_high << "-"
                   << "f" << f_low << " = "
                   << "0b";
  for (auto i{f_high}; i >= f_low; --i)
    cli::Cli::cout() << static_cast<bool>(state & (1u << i));
  cli::Cli::cout() << PROMPTENDL;
}

void Decoder::binaryState(uint16_t addr, uint16_t bin_addr, bool state) {
  cli::Cli::cout() << "Address " << addr << ": binary state " << bin_addr << "="
                   << state << PROMPTENDL;
}

void Decoder::analogFunction(uint16_t addr, uint8_t output, uint8_t value) {
  cli::Cli::cout() << "Address " << addr << ": analog function " << output
                   << "=" << value << PROMPTENDL;
}

void Decoder::serviceModeHook(bool) {}

void Decoder::serviceAck() {}

void Decoder::transmitBiDi(std::span<uint8_t const>) {}

bool Decoder::readCv(uint32_t cv_addr, bool, uint32_t pos) {
  auto const read_bit{static_cast<bool>(_cvs[cv_addr] & (1u << pos))};
  cli::Cli::cout() << "Read CV bit " << cv_addr << ":" << pos
                   << "==" << read_bit << PROMPTENDL;
  return read_bit;
}

uint8_t Decoder::readCv(uint32_t cv_addr, uint8_t) {
  auto const read_byte{
    static_cast<uint8_t>(cv_addr < size(_cvs) ? _cvs[cv_addr] : 0u)};
  cli::Cli::cout() << "Read CV byte " << cv_addr
                   << "==" << static_cast<uint32_t>(read_byte) << PROMPTENDL;
  return read_byte;
}

std::array<uint8_t, 4uz> Decoder::readCvs(uint32_t cv_addr) {
  std::array<uint8_t, 4uz> const read_bytes{
    cv_addr + 0uz < size(_cvs) ? _cvs[cv_addr + 0uz] : static_cast<uint8_t>(0u),
    cv_addr + 1uz < size(_cvs) ? _cvs[cv_addr + 1uz] : static_cast<uint8_t>(0u),
    cv_addr + 2uz < size(_cvs) ? _cvs[cv_addr + 2uz] : static_cast<uint8_t>(0u),
    cv_addr + 3uz < size(_cvs) ? _cvs[cv_addr + 3uz] : static_cast<uint8_t>(0u),
  };
  cli::Cli::cout() << "Read CV bytes " << cv_addr << "== ["         //
                   << ' ' << static_cast<uint32_t>(read_bytes[0uz]) //
                   << ' ' << static_cast<uint32_t>(read_bytes[1uz]) //
                   << ' ' << static_cast<uint32_t>(read_bytes[2uz]) //
                   << ' ' << static_cast<uint32_t>(read_bytes[3uz]) //
                   << " ]" << PROMPTENDL;
  return read_bytes;
}

bool Decoder::writeCv(uint32_t cv_addr, bool bit, uint32_t pos) {
  _cvs[cv_addr] =
    static_cast<uint8_t>((_cvs[cv_addr] & ~(1u << pos)) | (bit << pos));
  auto const read_bit{static_cast<bool>(_cvs[cv_addr] & (1u << pos))};
  cli::Cli::cout() << "Write CV bit " << cv_addr << ":" << pos << "="
                   << read_bit << PROMPTENDL;
  return read_bit;
}

uint8_t Decoder::writeCv(uint32_t cv_addr, uint8_t byte) {
  cli::Cli::cout() << "Write CV byte " << cv_addr << "="
                   << static_cast<uint32_t>(byte) << PROMPTENDL;
  return _cvs[cv_addr] = byte;
}

std::array<uint8_t, 4uz> Decoder::writeCvs(uint32_t cv_addr,
                                           std::span<uint8_t const> bytes) {
  for (auto i{0uz}; i < size(bytes); ++i)
    if (cv_addr + i < size(_cvs)) _cvs[cv_addr + i] = bytes[i];
  std::array<uint8_t, 4uz> const read_bytes{
    cv_addr + 0uz < size(_cvs) ? _cvs[cv_addr + 0uz] : static_cast<uint8_t>(0u),
    cv_addr + 1uz < size(_cvs) ? _cvs[cv_addr + 1uz] : static_cast<uint8_t>(0u),
    cv_addr + 2uz < size(_cvs) ? _cvs[cv_addr + 2uz] : static_cast<uint8_t>(0u),
    cv_addr + 3uz < size(_cvs) ? _cvs[cv_addr + 3uz] : static_cast<uint8_t>(0u),
  };
  cli::Cli::cout() << "Write CV bytes " << cv_addr << "== ["        //
                   << ' ' << static_cast<uint32_t>(read_bytes[0uz]) //
                   << ' ' << static_cast<uint32_t>(read_bytes[1uz]) //
                   << ' ' << static_cast<uint32_t>(read_bytes[2uz]) //
                   << ' ' << static_cast<uint32_t>(read_bytes[3uz]) //
                   << " ]" << PROMPTENDL;
  return read_bytes;
}
