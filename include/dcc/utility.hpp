// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// Utilities
///
/// \file   dcc/utility.hpp
/// \author Vincent Hamp
/// \date   29/11/2022

#pragma once

#include <static_math/static_math.h>
#include <cassert>
#include <concepts>
#include <cstdint>
#include <cstring>
#include <utility>
#include <ztl/enum.hpp>
#include <ztl/math.hpp>
#include "address.hpp"
#include "crc8.hpp"
#include "exor.hpp"
#include "instruction.hpp"
#include "packet.hpp"

#if __has_include(<stdfloat>)
#  include <stdfloat>
#endif

namespace dcc {

/// Data to uint16_t
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return uint16_t
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint16_t data2uint16(RandomIt first) {
  return static_cast<uint16_t>(static_cast<uint32_t>(first[0uz]) << 8u |
                               static_cast<uint32_t>(first[1uz]) << 0u);
}

/// Data to uint32_t
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return uint32_t
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint32_t data2uint32(RandomIt first) {
  return static_cast<uint32_t>(first[0uz]) << 24u |
         static_cast<uint32_t>(first[1uz]) << 16u |
         static_cast<uint32_t>(first[2uz]) << 8u |
         static_cast<uint32_t>(first[3uz]) << 0u;
}

/// uint16 to data
///
/// \tparam OutputIt  std::output_iterator
/// \param  hword     Half-word to convert
/// \param  out       Beginning of the destination range
/// \return Output iterator one past the last element copied
template<std::output_iterator<uint8_t> OutputIt>
constexpr auto uint16_2data(uint16_t hword, OutputIt out) {
  *out++ = static_cast<uint8_t>(hword >> 8u);
  *out++ = static_cast<uint8_t>(hword >> 0u);
  return out;
}

/// uint32_t to data
///
/// \tparam OutputIt  std::output_iterator
/// \param  word      Word to convert
/// \param  out       Beginning of the destination range
/// \return Output iterator one past the last element copied
template<std::output_iterator<uint8_t> OutputIt>
constexpr auto uint32_2data(uint32_t word, OutputIt out) {
  *out++ = static_cast<uint8_t>(word >> 24u);
  *out++ = static_cast<uint8_t>(word >> 16u);
  *out++ = static_cast<uint8_t>(word >> 8u);
  *out++ = static_cast<uint8_t>(word >> 0u);
  return out;
}

/// Make decoder control - digital decoder reset packet
///
/// \param  addr  Address
/// \return Decoder control - digital decoder reset packet
constexpr auto make_reset_packet(Address addr) {
  assert(addr.type == Address::Broadcast || addr.type == Address::BasicLoco ||
         addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b0000'0000u;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make decoder control - digital decoder reset packet
///
/// \param  addr  Address
/// \return Decoder control - digital decoder reset packet
constexpr auto make_reset_packet(Address::value_type addr = 0u) {
  return make_reset_packet(
    {.value = addr,
     .type = !addr
               ? Address::Broadcast
               : (addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco)});
}

/// Make decoder control - hard reset packet
///
/// \param  addr  Address
/// \return Decoder control - hard reset packet
constexpr auto make_hard_reset_packet(Address addr) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b0000'0001u;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make decoder control - hard reset packet
///
/// \param  addr  Address
/// \return Decoder control - hard reset packet
constexpr auto make_hard_reset_packet(Address::value_type addr = 0u) {
  return make_hard_reset_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco});
}

/// Make decoder control - factory test packet
///
/// \param  addr  Address
/// \param  bit0  Bit0 of the instruction byte
/// \param  bytes Additional bytes to append
/// \return Decoder control - factory test packet
constexpr auto make_factory_test_packet(Address addr,
                                        bool bit0,
                                        std::span<uint8_t const> bytes = {}) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b0000'0010u | bit0);
  last = std::copy(cbegin(bytes), cend(bytes), last);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make decoder control - factory test packet
///
/// \param  addr  Address
/// \param  bit0  Bit0 of the instruction byte
/// \param  bytes Additional bytes to append
/// \return Decoder control - factory test packet
constexpr auto make_factory_test_packet(Address::value_type addr,
                                        bool bit0,
                                        std::span<uint8_t const> bytes = {}) {
  return make_factory_test_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    bit0,
    bytes);
}

/// Make decoder control - set advanced addressing packet
///
/// \param  addr    Address
/// \param  cv29_5  CV29:5
/// \return Decoder control - set advanced addressing packet
constexpr auto make_set_advanced_addressing_packet(Address addr, bool cv29_5) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b0000'1010u | cv29_5);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make decoder control - set advanced addressing packet
///
/// \param  addr    Address
/// \param  cv29_5  CV29:5
/// \return Decoder control - set advanced addressing packet
constexpr auto make_set_advanced_addressing_packet(Address::value_type addr,
                                                   bool cv29_5) {
  return make_set_advanced_addressing_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    cv29_5);
}

/// Make decoder control - decoder acknowledgement request packet
///
/// \param  addr  Address
/// \return Decoder control - decoder acknowledgement request packet
constexpr auto make_ack_request_packet(Address addr) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b0000'1111u;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make decoder control - decoder acknowledgement request packet
///
/// \param  addr  Address
/// \return Decoder control - decoder acknowledgement request packet
constexpr auto make_ack_request_packet(Address::value_type addr) {
  return make_ack_request_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco});
}

/// Make consist control - set consist address packet
///
/// \param  addr  Address
/// \param  cv19  CV19
/// \return Consist control - set consist address packet
constexpr auto make_set_consist_address_packet(Address addr, uint8_t cv19) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b0001'0010u | (cv19 >> 7u));
  *last++ = static_cast<uint8_t>(cv19 & 0b0111'1111u);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make consist control - set consist address packet
///
/// \param  addr  Address
/// \param  cv19  CV19
/// \return Consist control - set consist address packet
constexpr auto make_set_consist_address_packet(Address::value_type addr,
                                               uint8_t cv19) {
  return make_set_consist_address_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    cv19);
}

/// Make advanced operations - speed, direction and functions packet
///
/// \param  addr      Address
/// \param  rggggggg  Speed and direction byte
/// \param  fs...     Functions
/// \return Advanced operations - speed, direction and functions packet
constexpr auto make_speed_direction_and_functions_packet(
  Address addr, uint8_t rggggggg, std::unsigned_integral auto... fs)
  requires(sizeof...(fs) >= 1uz && sizeof...(fs) <= 4uz)
{
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b0011'1100u;
  *last++ = rggggggg;
  ((*last++ = static_cast<uint8_t>(fs)), ...);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make advanced operations - speed, direction and functions packet
///
/// \param  addr      Address
/// \param  rggggggg  Speed and direction byte
/// \param  fs...     Functions
/// \return Advanced operations - speed, direction and functions packet
constexpr auto make_speed_direction_and_functions_packet(
  Address::value_type addr, uint8_t rggggggg, std::unsigned_integral auto... fs)
  requires(sizeof...(fs) >= 1uz && sizeof...(fs) <= 4uz)
{
  return make_speed_direction_and_functions_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    rggggggg,
    fs...);
}

/// Make advanced operations - analog function group packet
///
/// \param  addr      Address
/// \param  ssssssss  Output
/// \param  dddddddd  Data
/// \return Advanced operations - analog function group packet
constexpr auto make_analog_function_group_packet(Address addr,
                                                 uint8_t ssssssss,
                                                 uint8_t dddddddd) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b0011'1101u;
  *last++ = ssssssss;
  *last++ = dddddddd;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make advanced operations - analog function group packet
///
/// \param  addr      Address
/// \param  ssssssss  Channel
/// \param  dddddddd  Value
/// \return Advanced operations - analog function group packet
constexpr auto make_analog_function_group_packet(Address::value_type addr,
                                                 uint8_t ssssssss,
                                                 uint8_t dddddddd) {
  return make_analog_function_group_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    ssssssss,
    dddddddd);
}

enum struct Consist : uint8_t {
  NotPart = 0b00u,
  Leading = 0b10u,
  Middle = 0b01u,
  Rear = 0b11u
};

/// Make advanced operations - special operating modes packet
///
/// \param  addr      Address
/// \param  cc        Position in a consist
/// \param  shunting  Shunting function
/// \param  west      West bit
/// \param  east      East bit
/// \param  man       MAN function
/// \return Advanced operations - special operating modes packet
constexpr auto make_special_operating_modes_packet(
  Address addr, Consist cc, bool shunting, bool west, bool east, bool man) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b0011'1110u;
  *last++ = static_cast<uint8_t>(man << 7u | east << 6u | west << 5u |
                                 shunting << 4u | std::to_underlying(cc) << 2u);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make advanced operations - special operating modes packet
///
/// \param  addr      Address
/// \param  cc        Position in a consist
/// \param  shunting  Shunting function
/// \param  west      West bit
/// \param  east      East bit
/// \param  man       MAN function
/// \return Advanced operations - special operating modes packet
constexpr auto make_special_operating_modes_packet(Address::value_type addr,
                                                   Consist cc,
                                                   bool shunting,
                                                   bool west,
                                                   bool east,
                                                   bool man) {
  return make_special_operating_modes_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    cc,
    shunting,
    west,
    east,
    man);
}

/// Make advanced operations - 128 speed step control packet
///
/// \param  addr      Address
/// \param  rggggggg  Speed and direction byte
/// \return Advanced operations - 128 speed step control packet
constexpr auto make_128_speed_step_control_packet(Address addr,
                                                  uint8_t rggggggg) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b0011'1111u;
  *last++ = rggggggg;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make advanced operations - 128 speed step control packet
///
/// \param  addr      Address
/// \param  rggggggg  Speed and direction byte
/// \return Advanced operations - 128 speed step control packet
constexpr auto make_128_speed_step_control_packet(Address::value_type addr,
                                                  uint8_t rggggggg) {
  return make_128_speed_step_control_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    rggggggg);
}

/// Make speed and direction packet
///
/// \param  addr    Address
/// \param  rggggg  Speed and direction byte
/// \return Speed and direction packet
constexpr auto make_speed_and_direction_packet(Address addr, uint8_t rggggg) {
  assert(addr.type == Address::Broadcast || addr.type == Address::BasicLoco ||
         addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b0100'0000u | rggggg;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make speed and direction packet
///
/// \param  addr    Address
/// \param  rggggg  Speed and direction byte
/// \return Speed and direction packet
constexpr auto make_speed_and_direction_packet(Address::value_type addr,
                                               uint8_t rggggg) {
  return make_speed_and_direction_packet(
    {.value = addr,
     .type = !addr
               ? Address::Broadcast
               : (addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco)},
    rggggg);
}

/// Make function group - F0-F4 packet
///
/// \param  addr  Address
/// \param  state F4-F0 state
/// \return Function group - F0-F4 packet
constexpr auto make_f0_f4_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1000'0000u | (state & 0b1u) << 4u |
                                 (state & 0x1Fu) >> 1u);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make function group - F0-F4 packet
///
/// \param  addr  Address
/// \param  state F4-F0 state
/// \return Function group - F0-F4 packet
constexpr auto make_f0_f4_packet(Address::value_type addr, uint8_t state) {
  return make_f0_f4_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make function group - F9-F12 packet
///
/// \param  addr  Address
/// \param  state F12-F9 state
/// \return Function group - F9-F12 packet
constexpr auto make_f9_f12_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1010'0000u | (state & 0xFu);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make function group - F9-F12 packet
///
/// \param  addr  Address
/// \param  state F12-F9 state
/// \return Function group - F9-F12 packet
constexpr auto make_f9_f12_packet(Address::value_type addr, uint8_t state) {
  return make_f9_f12_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make function group - F5-F8 packet
///
/// \param  addr  Address
/// \param  state F8-F5 state
/// \return Function group - F5-F8 packet
constexpr auto make_f5_f8_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1011'0000u | (state & 0xFu);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make function group - F5-F8 packet
///
/// \param  addr  Address
/// \param  state F8-F5 state
/// \return Function group - F5-F8 packet
constexpr auto make_f5_f8_packet(Address::value_type addr, uint8_t state) {
  return make_f5_f8_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make feature expansion - binary state long packet
///
/// \param  addr      Address
/// \param  bin_addr  Binary state address
/// \param  d         Binary state
/// \return Feature expansion - binary state long packet
constexpr auto
make_binary_state_long_packet(Address addr, uint16_t bin_addr, bool d) {
  assert(addr.type == Address::Broadcast || addr.type == Address::BasicLoco ||
         addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1100'0000u;
  *last++ =
    static_cast<uint8_t>(static_cast<uint32_t>(d) << 7u | (bin_addr & 0x7Fu));
  *last++ = static_cast<uint8_t>(bin_addr >> 7u);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - binary state long packet
///
/// \param  addr      Address
/// \param  bin_addr  Binary state address
/// \param  d         Binary state
/// \return Feature expansion - binary state long packet
constexpr auto make_binary_state_long_packet(Address::value_type addr,
                                             uint16_t bin_addr,
                                             bool d) {
  return make_binary_state_long_packet(
    {.value = addr,
     .type = !addr
               ? Address::Broadcast
               : (addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco)},
    bin_addr,
    d);
}

/// Make feature expansion - time packet
///
/// \param  weekday Weekday
/// \param  hour    Hour
/// \param  min     Minute
/// \param  acc     Acceleration factor
/// \param  update  Abrupt update
/// \return Feature expansion - time packet
constexpr auto make_time_packet(
  uint8_t weekday, uint8_t hour, uint8_t min, uint8_t acc, bool update) {
  assert(weekday <= 7u && hour <= 23u && min <= 59 && acc <= 63u);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({0u, Address::Broadcast}, first)};
  *last++ = 0b1100'0001u;
  *last++ = min;
  *last++ = static_cast<uint8_t>(weekday << 5u | hour);
  *last++ = static_cast<uint8_t>(update << 7u | acc);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - date packet
///
/// \param  day   Day
/// \param  month Month
/// \param  year  Year
/// \return Feature expansion - date packet
constexpr auto make_date_packet(uint8_t day, uint8_t month, uint16_t year) {
  assert(day >= 1u && day <= 7u && month >= 1u && month <= 12u &&
         year <= 4095u);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({0u, Address::Broadcast}, first)};
  *last++ = 0b1100'0001u;
  *last++ = static_cast<uint8_t>(0b0100'0000 | day);
  *last++ = static_cast<uint8_t>(month << 4u | year >> 8u);
  *last++ = static_cast<uint8_t>(year);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

#if defined(__STDCPP_FLOAT16_T__)
/// Make feature expansion - time scale packet
///
/// \param  scale
/// \return Feature expansion - time scale packet
constexpr auto make_time_scale_packet(std::float16_t scale) {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({0u, Address::Broadcast}, first)};
  *last++ = 0b1100'0001u;
  *last++ = 0b1011'1111u;
  std::array<uint8_t, sizeof(scale)> buf{};
  memcpy(data(buf), &scale, sizeof(scale));
  *last++ = buf[1uz];
  *last++ = buf[0uz];
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}
#else
/// Convert float32_t to float16_t
///
/// \param  f32 float32_t
/// \return float16_t
constexpr uint16_t float32_to_float16(float f32) {
  uint32_t x;
  memcpy(&x, &f32, sizeof(x));

  uint32_t const sign{(x >> 16u) & 0x8000u};
  int32_t exp{static_cast<int32_t>((x >> 23u) & 0xFFu) - 127 + 15};
  uint32_t mant{x & 0x7F'FFFFu};

  // Handle Inf/NaN/overflow
  if (exp >= 0x1F) {
    if (exp == 0x1F && mant != 0) return static_cast<uint16_t>(sign | 0x7E00);
    else return static_cast<uint16_t>(sign | 0x7C00u);
  }

  // Handle subnormals and underflow
  if (exp <= 0) {
    // Too small → becomes signed zero
    if (exp < -10) return static_cast<uint16_t>(sign);

    // Normalize mantissa with hidden 1 bit
    mant |= 0x80'0000u;

    // Right shift to fit into 10-bit mantissa
    int const shift{1 - exp};
    uint32_t mant16{mant >> (shift + 13)};

    // Rounding bits
    uint32_t round_mask{(1u << (shift + 13)) - 1u};
    uint32_t round_bits{mant & round_mask};

    // IEEE-754 round-to-nearest-even
    if (round_bits > (1u << (shift + 12)) ||
        (round_bits == (1u << (shift + 12)) && (mant16 & 1u))) {
      mant16++;
    }

    return static_cast<uint16_t>(sign | mant16);
  }

  // Normalized numbers
  uint32_t mant16{mant >> 13u};
  uint32_t const round_bits{mant & 0x1FFFu};

  // IEEE-754 round-to-nearest-even
  if (round_bits > 0x1000u || (round_bits == 0x1000u && (mant16 & 1u))) {
    mant16++;
    // Mantissa overflow
    if (mant16 == 0x400u) {
      mant16 = 0u;
      exp++;
      // Infinity
      if (exp >= 0x1F) return static_cast<uint16_t>(sign | 0x7C00u);
    }
  }

  return static_cast<uint16_t>(sign | static_cast<uint32_t>(exp << 10) |
                               mant16);
}

/// Convert float16_t to float32_t
///
/// \param  f16 float16_t
/// \return float32_t
constexpr float float16_to_float32(uint16_t f16) {
  uint32_t const sign{(f16 & 0x8000u) << 16u};
  uint32_t exp{(f16 >> 10u) & 0x1Fu};
  uint32_t mant{f16 & 0x3FFu};

  uint32_t tmp{};

  if (exp == 0u) {
    // Zero
    if (mant == 0) tmp = sign;
    else {
      // Subnormal → normalized
      exp = 1u;
      while ((mant & 0x400u) == 0u) {
        mant <<= 1u;
        exp--;
      }
      mant &= 0x3FF;
      exp = exp - 15u + 127u;
      tmp = sign | (exp << 23u) | (mant << 13u);
    }
  }
  // Inf or NaN
  else if (exp == 0x1F)
    tmp = sign | 0x7F800000 | (mant << 13u);
  // Normalized number
  else {
    exp = exp - 15u + 127u;
    tmp = sign | (exp << 23u) | (mant << 13u);
  }

  float f{};
  memcpy(&f, &tmp, sizeof(f));
  return f;
}

/// Make feature expansion - time scale packet
///
/// \param  scale
/// \return Feature expansion - time scale packet
constexpr auto make_time_scale_packet(float scale) {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({0u, Address::Broadcast}, first)};
  *last++ = 0b1100'0001u;
  *last++ = 0b1011'1111u;
  auto const f16{float32_to_float16(scale)};
  *last++ = static_cast<uint8_t>(f16 >> 8u);
  *last++ = static_cast<uint8_t>(f16 >> 0u);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

#endif

/// Make feature expansion - system time packet
///
/// \param  ms  Time [ms]
/// \return Feature expansion - system time packet
constexpr auto make_system_time_packet(uint16_t ms) {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({0u, Address::Broadcast}, first)};
  *last++ = 0b1100'0010u;
  *last++ = static_cast<uint8_t>(ms >> 8u);
  *last++ = static_cast<uint8_t>(ms >> 0u);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Loco features for command station feature identification instruction
enum struct LocoFeatures : uint16_t {
  BasicAddresses100_127AsExtended = 1u << 0u,
  ExtendedAddresses10000_10239 = 1u << 1u,
  SpeedSteps128 = 1u << 2u,
  SDF = 1u << 3u,
  PomWrite = 1u << 4u,
  XpomWrite = 1u << 5u,
  Reserved6 = 1u << 6u,
  Reserved7 = 1u << 7u,
  F13_F28 = 1u << 8u,
  F29_F68 = 1u << 9u,
  BinaryStateShort = 1u << 10u,
  BinaryStateLong = 1u << 11u,
  AnalogFunction = 1u << 12u,
  SpecialOperatingModes = 1u << 13u,
  Reserved14 = 1u << 14u,
  Reserved15 = 1u << 15u
};

ZTL_MAKE_ENUM_STRUCT_FLAGS(LocoFeatures)

/// Accessory and broadcast features for command station feature identification
/// instruction
enum struct AccessoryBroadcastFeatures : uint16_t {
  AddressesOffsetBy4 = 1u << 0u,
  Extended = 1u << 1u,
  Reserved2 = 1u << 2u,
  PomWrite = 1u << 3u,
  Reserved4 = 1u << 4u,
  Reserved5 = 1u << 5u,
  Reserved6 = 1u << 6u,
  Reserved7 = 1u << 7u,
  Time = 1u << 8u,
  Date = 1u << 9u,
  TimeScale = 1u << 10u,
  SystemTime = 1u << 11u,
  Reserved12 = 1u << 12u,
  Reserved13 = 1u << 13u,
  Reserved14 = 1u << 14u,
  Reserved15 = 1u << 15u
};

ZTL_MAKE_ENUM_STRUCT_FLAGS(AccessoryBroadcastFeatures)

/// BiDi features for command station feature identification instruction
enum struct BiDiFeatures : uint16_t {
  RailCom = 1u << 0u,
  DccA = 1u << 1u,
  NopForAccessories = 1u << 2u,
  PomRead = 1u << 3u,
  XpomRead = 1u << 4u,
  PomID12 = 1u << 5u,
  AdrsID4 = 1u << 6u,
  Reserved7 = 1u << 7u,
  AppDynContainerLevels = 1u << 8u,
  AppDynOperatingParams = 1u << 9u,
  AppDynTrackVoltage = 1u << 10u,
  Reserved11 = 1u << 11u,
  Reserved12 = 1u << 12u,
  Reserved13 = 1u << 13u,
  Reserved14 = 1u << 14u,
  RailComPlus = 1u << 15u
};

ZTL_MAKE_ENUM_STRUCT_FLAGS(BiDiFeatures)

/// Make feature expansion - command station feature identification
///
/// \param  iiii              Bitmask index
/// \param  dddddddd_dddddddd Bitmask
/// \return Feature expansion - command station feature identification
constexpr auto
make_command_station_feature_identification_packet(uint8_t iiii,
                                                   uint16_t dddddddd_dddddddd) {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({0u, Address::Broadcast}, first)};
  *last++ = 0b1100'0011u;
  *last++ = 0b1111'0000u | iiii;
  last = uint16_2data(dddddddd_dddddddd, last);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - command station feature identification
///
/// \param  f Features
/// \return Feature expansion - command station feature identification
template<typename F>
requires(std::same_as<F, LocoFeatures> ||
         std::same_as<F, AccessoryBroadcastFeatures> ||
         std::same_as<F, BiDiFeatures>)
constexpr auto make_command_station_feature_identification_packet(F f) {
  if constexpr (std::same_as<F, LocoFeatures>)
    return make_command_station_feature_identification_packet(
      0b1111u, std::to_underlying(f));
  else if constexpr (std::same_as<F, AccessoryBroadcastFeatures>)
    return make_command_station_feature_identification_packet(
      0b1110u, std::to_underlying(f));
  else if constexpr (std::same_as<F, BiDiFeatures>)
    return make_command_station_feature_identification_packet(
      0b1101u, std::to_underlying(f));
}

/// Make feature expansion - F29-F36 packet
///
/// \param  addr  Address
/// \param  state F36-F29 state
/// \return Feature expansion - F29-F36 packet
constexpr auto make_f29_f36_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1101'1000u;
  *last++ = state;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - F29-F36 packet
///
/// \param  addr  Address
/// \param  state F36-F29 state
/// \return Feature expansion - F29-F36 packet
constexpr auto make_f29_f36_packet(Address::value_type addr, uint8_t state) {
  return make_f29_f36_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make feature expansion - F37-F44 packet
///
/// \param  addr  Address
/// \param  state F44-F37 state
/// \return Feature expansion - F37-F44 packet
constexpr auto make_f37_f44_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1101'1001u;
  *last++ = state;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - F37-F44 packet
///
/// \param  addr  Address
/// \param  state F44-F37 state
/// \return Feature expansion - F37-F44 packet
constexpr auto make_f37_f44_packet(Address::value_type addr, uint8_t state) {
  return make_f37_f44_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make feature expansion - F45-F52 packet
///
/// \param  addr  Address
/// \param  state F52-F45 state
/// \return Feature expansion - F45-F52 packet
constexpr auto make_f45_f52_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1101'1010u;
  *last++ = state;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - F45-F52 packet
///
/// \param  addr  Address
/// \param  state F52-F45 state
/// \return Feature expansion - F45-F52 packet
constexpr auto make_f45_f52_packet(Address::value_type addr, uint8_t state) {
  return make_f45_f52_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make feature expansion - F53-F60 packet
///
/// \param  addr  Address
/// \param  state F60-F53 state
/// \return Feature expansion - F53-F60 packet
constexpr auto make_f53_f60_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1101'1011u;
  *last++ = state;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - F53-F60 packet
///
/// \param  addr  Address
/// \param  state F60-F53 state
/// \return Feature expansion - F53-F60 packet
constexpr auto make_f53_f60_packet(Address::value_type addr, uint8_t state) {
  return make_f53_f60_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make feature expansion - F61-F68 packet
///
/// \param  addr  Address
/// \param  state F68-F61 state
/// \return Feature expansion - F61-F68 packet
constexpr auto make_f61_f68_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1101'1100u;
  *last++ = state;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - F61-F68 packet
///
/// \param  addr  Address
/// \param  state F68-F61 state
/// \return Feature expansion - F61-F68 packet
constexpr auto make_f61_f68_packet(Address::value_type addr, uint8_t state) {
  return make_f61_f68_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make feature expansion - binary state short packet
///
/// \param  addr      Address
/// \param  bin_addr  Binary state address
/// \param  d         Binary state
/// \return Feature expansion - binary state short packet
constexpr auto
make_binary_state_short_packet(Address addr, uint8_t bin_addr, bool d) {
  assert(addr.type == Address::Broadcast || addr.type == Address::BasicLoco ||
         addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1101'1101u;
  *last++ =
    static_cast<uint8_t>(static_cast<uint32_t>(d) << 7u | (bin_addr & 0x7Fu));
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - binary state short packet
///
/// \param  addr      Address
/// \param  bin_addr  Binary state address
/// \param  d         Binary state
/// \return Feature expansion - binary state short packet
constexpr auto make_binary_state_short_packet(Address::value_type addr,
                                              uint8_t bin_addr,
                                              bool d) {
  return make_binary_state_short_packet(
    {.value = addr,
     .type = !addr
               ? Address::Broadcast
               : (addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco)},
    bin_addr,
    d);
}

/// Make feature expansion - F13-20 packet
///
/// \param  addr  Address
/// \param  state F13-20 state
/// \return Feature expansion - F13-20 packet
constexpr auto make_f13_f20_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1101'1110u;
  *last++ = state;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - F13-20 packet
///
/// \param  addr  Address
/// \param  state F13-20 state
/// \return Feature expansion - F13-20 packet
constexpr auto make_f13_f20_packet(Address::value_type addr, uint8_t state) {
  return make_f13_f20_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make feature expansion - F21-28 packet
///
/// \param  addr  Address
/// \param  state F21-28 state
/// \return Feature expansion - F21-28 packet
constexpr auto make_f21_f28_packet(Address addr, uint8_t state) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = 0b1101'1111u;
  *last++ = state;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make feature expansion - F21-28 packet
///
/// \param  addr  Address
/// \param  state F21-28 state
/// \return Feature expansion - F21-28 packet
constexpr auto make_f21_f28_packet(Address::value_type addr, uint8_t state) {
  return make_f21_f28_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    state);
}

/// Make CV access long form packet for verifying CV
///
/// \param  addr    Address
/// \param  cv_addr CV address
/// \param  byte    CV value
/// \return CV access long form packet for verifying CV
constexpr auto make_cv_access_long_verify_packet(Address addr,
                                                 uint32_t cv_addr,
                                                 uint8_t byte = 0u) {
  assert(addr.type == Address::Broadcast ||        //
         addr.type == Address::BasicLoco ||        //
         addr.type == Address::ExtendedLoco ||     //
         addr.type == Address::BasicAccessory ||   //
         addr.type == Address::ExtendedAccessory); //
  assert(cv_addr < smath::pow(2u, 10u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1110'0100u | (cv_addr & 0x3FFu) >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr);
  *last++ = byte;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access long form packet for writing CV
///
/// \param  addr    Address
/// \param  cv_addr CV address
/// \param  byte    CV value
/// \return CV access long form packet for writing CV
constexpr auto
make_cv_access_long_write_packet(Address addr, uint32_t cv_addr, uint8_t byte) {
  assert(addr.type == Address::Broadcast ||        //
         addr.type == Address::BasicLoco ||        //
         addr.type == Address::ExtendedLoco ||     //
         addr.type == Address::BasicAccessory ||   //
         addr.type == Address::ExtendedAccessory); //
  assert(cv_addr < smath::pow(2u, 10u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1110'1100u | (cv_addr & 0x3FFu) >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr);
  *last++ = byte;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access long form packet for verifying CV bit
///
/// \param  addr    Address
/// \param  cv_addr CV address
/// \param  bit     Bit
/// \param  pos     Bit position
/// \return CV access long form packet for verifying CV bit
constexpr auto make_cv_access_long_verify_packet(Address addr,
                                                 uint32_t cv_addr,
                                                 bool bit,
                                                 uint32_t pos) {
  assert(addr.type == Address::Broadcast ||        //
         addr.type == Address::BasicLoco ||        //
         addr.type == Address::ExtendedLoco ||     //
         addr.type == Address::BasicAccessory ||   //
         addr.type == Address::ExtendedAccessory); //
  assert(cv_addr < smath::pow(2u, 10u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1110'1000u | (cv_addr & 0x3FFu) >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr);
  auto const d{static_cast<uint32_t>(bit) << 3u};
  *last++ = static_cast<uint8_t>(0b1110'0000u | d | (pos & 0b111u));
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access long form packet for writing CV bit
///
/// \param  addr    Address
/// \param  cv_addr CV address
/// \param  bit     Bit
/// \param  pos     Bit position
/// \return CV access long form packet for writing CV bit
constexpr auto make_cv_access_long_write_packet(Address addr,
                                                uint32_t cv_addr,
                                                bool bit,
                                                uint32_t pos) {
  assert(addr.type == Address::Broadcast ||        //
         addr.type == Address::BasicLoco ||        //
         addr.type == Address::ExtendedLoco ||     //
         addr.type == Address::BasicAccessory ||   //
         addr.type == Address::ExtendedAccessory); //
  assert(cv_addr < smath::pow(2u, 10u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1110'1000u | (cv_addr & 0x3FFu) >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr);
  auto const d{static_cast<uint32_t>(bit) << 3u};
  *last++ = static_cast<uint8_t>(0b1111'0000u | d | (pos & 0b111u));
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access long form service packet for verifying CV
///
/// \param  cv_addr CV address
/// \param  byte    CV value
/// \return CV access long form service packet for verifying CV
constexpr auto make_cv_access_long_verify_service_packet(uint32_t cv_addr,
                                                         uint8_t byte) {
  assert(cv_addr < smath::pow(2u, 10u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{first};
  *last++ = static_cast<uint8_t>(0b0111'0100u | (cv_addr & 0x3FFu) >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr);
  *last++ = byte;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access long form service packet for writing CV
///
/// \param  cv_addr CV address
/// \param  byte    CV value
/// \return CV access long form service packet for writing CV
constexpr auto make_cv_access_long_write_service_packet(uint32_t cv_addr,
                                                        uint8_t byte) {
  assert(cv_addr < smath::pow(2u, 10u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{first};
  *last++ = static_cast<uint8_t>(0b0111'1100u | (cv_addr & 0x3FFu) >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr);
  *last++ = byte;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access long form service packet for verifying CV bit
///
/// \param  cv_addr CV address
/// \param  bit     Bit
/// \param  pos     Bit position
/// \return CV access long form service packet for verifying CV bit
constexpr auto make_cv_access_long_verify_service_packet(uint32_t cv_addr,
                                                         bool bit,
                                                         uint32_t pos) {
  assert(cv_addr < smath::pow(2u, 10u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{first};
  *last++ = static_cast<uint8_t>(0b0111'1000u | (cv_addr & 0x3FFu) >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr);
  auto const d{static_cast<uint32_t>(bit) << 3u};
  *last++ = static_cast<uint8_t>(0b1110'0000u | d | (pos & 0b111u));
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access long form service packet for writing CV bit
///
/// \param  cv_addr CV address
/// \param  bit     Bit
/// \param  pos     Bit position
/// \return CV access long form service packet for writing CV bit
constexpr auto make_cv_access_long_write_service_packet(uint32_t cv_addr,
                                                        bool bit,
                                                        uint32_t pos) {
  assert(cv_addr < smath::pow(2u, 10u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{first};
  *last++ = static_cast<uint8_t>(0b0111'1000u | (cv_addr & 0x3FFu) >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr);
  auto const d{static_cast<uint32_t>(bit) << 3u};
  *last++ = static_cast<uint8_t>(0b1111'0000u | d | (pos & 0b111u));
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access short form packet for writing CV
///
/// \param  addr    Address
/// \param  kkkk    CV identifier
/// \param  byte1   First CV value
/// \param  byte2   Second CV value
/// \return CV access long form packet for writing CV
constexpr auto make_cv_access_short_write_packet(Address addr,
                                                 uint8_t kkkk,
                                                 uint8_t byte1,
                                                 uint8_t byte2 = 0u) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  assert(kkkk == 0b0010u || // CV23
         kkkk == 0b0011u || // CV24
         kkkk == 0b0100u || // CV17/18
         kkkk == 0b0101u || // CV31/32
         kkkk == 0b0110u);  // CV19/20
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1111'0000u | kkkk);
  *last++ = byte1;
  if (kkkk == 0b0100u || kkkk == 0b0101u || kkkk == 0b0110u) *last++ = byte2;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access short form packet for writing CV
///
/// \param  addr    Address
/// \param  kkkk    CV identifier
/// \param  byte1   First CV value
/// \param  byte2   Second CV value
/// \return CV access long form packet for writing CV
constexpr auto make_cv_access_short_write_packet(Address::value_type addr,
                                                 uint8_t kkkk,
                                                 uint8_t byte1,
                                                 uint8_t byte2 = 0u) {
  return make_cv_access_short_write_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    kkkk,
    byte1,
    byte2);
}

/// Make CV access XPOM packet for verifying CVs
///
/// \param  addr    Address
/// \param  ss      Sequence number
/// \param  cv_addr CV address
/// \return CV access XPOM packet for verifying CVs
constexpr auto
make_cv_access_xpom_verify_packet(Address addr, uint8_t ss, uint32_t cv_addr) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  assert(cv_addr < smath::pow(2u, 24u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1110'0100 | ss);
  *last++ = static_cast<uint8_t>(cv_addr >> 16u);
  *last++ = static_cast<uint8_t>(cv_addr >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr >> 0u);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access XPOM packet for verifying CVs
///
/// \param  addr    Address
/// \param  ss      Sequence number
/// \param  cv_addr CV address
/// \return CV access XPOM packet for verifying CVs
constexpr auto make_cv_access_xpom_verify_packet(Address::value_type addr,
                                                 uint8_t ss,
                                                 uint32_t cv_addr) {
  return make_cv_access_xpom_verify_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    ss,
    cv_addr);
}

/// Make CV access XPOM packet for writing CVs
///
/// \param  addr    Address
/// \param  ss      Sequence number
/// \param  cv_addr CV address
/// \param  cvs...  CV values
/// \return CV access XPOM packet for writing CVs
constexpr auto
make_cv_access_xpom_write_packet(Address addr,
                                 uint8_t ss,
                                 uint32_t cv_addr,
                                 std::unsigned_integral auto... cvs)
  requires(sizeof...(cvs) >= 1uz && sizeof...(cvs) <= 4uz &&
           ((!std::same_as<decltype(cvs), bool>) && ...))
{
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  assert(cv_addr < smath::pow(2u, 24u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1110'1100 | ss);
  *last++ = static_cast<uint8_t>(cv_addr >> 16u);
  *last++ = static_cast<uint8_t>(cv_addr >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr >> 0u);
  ((*last++ = static_cast<uint8_t>(cvs)), ...);
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access XPOM packet for writing CVs
///
/// \param  addr    Address
/// \param  ss      Sequence number
/// \param  cv_addr CV address
/// \param  cvs...  CV values
/// \return CV access XPOM packet for writing CVs
constexpr auto
make_cv_access_xpom_write_packet(Address::value_type addr,
                                 uint8_t ss,
                                 uint32_t cv_addr,
                                 std::unsigned_integral auto... cvs)
  requires(sizeof...(cvs) >= 1uz && sizeof...(cvs) <= 4uz &&
           ((!std::same_as<decltype(cvs), bool>) && ...))
{
  return make_cv_access_xpom_write_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    ss,
    cv_addr,
    cvs...);
}

/// Make CV access XPOM packet for writing CV bit
///
/// \param  addr    Address
/// \param  ss      Sequence number
/// \param  cv_addr CV address
/// \param  bit     Bit
/// \param  pos     Bit position
/// \return CV access XPOM packet for writing CV bit
constexpr auto make_cv_access_xpom_write_packet(
  Address addr, uint8_t ss, uint32_t cv_addr, bool bit, uint32_t pos) {
  assert(addr.type == Address::BasicLoco || addr.type == Address::ExtendedLoco);
  assert(cv_addr < smath::pow(2u, 24u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = static_cast<uint8_t>(0b1110'1000 | ss);
  *last++ = static_cast<uint8_t>(cv_addr >> 16u);
  *last++ = static_cast<uint8_t>(cv_addr >> 8u);
  *last++ = static_cast<uint8_t>(cv_addr >> 0u);
  auto const d{static_cast<uint32_t>(bit) << 3u};
  *last++ = static_cast<uint8_t>(0b1111'0000u | d | (pos & 0b111u));
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make CV access XPOM packet for writing CV bit
///
/// \param  addr    Address
/// \param  ss      Sequence number
/// \param  cv_addr CV address
/// \param  bit     Bit
/// \param  pos     Bit position
/// \return CV access XPOM packet for writing CV bit
constexpr auto make_cv_access_xpom_write_packet(Address::value_type addr,
                                                uint8_t ss,
                                                uint32_t cv_addr,
                                                bool bit,
                                                uint32_t pos) {
  return make_cv_access_xpom_write_packet(
    {.value = addr,
     .type = addr <= 127u ? Address::BasicLoco : Address::ExtendedLoco},
    ss,
    cv_addr,
    bit,
    pos);
}

/// Make basic accessory packet
///
/// \param  addr  Address
/// \param  r     Select pair of outputs
/// \param  d     State
/// \return Basic accessory packet
constexpr auto make_basic_accessory_packet(Address addr, bool r, bool d) {
  assert(addr.type == Address::BasicAccessory);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *(first + 1) = static_cast<uint8_t>(*(first + 1) | (d << 3u) | (r << 0u));
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make basic accessory packet
///
/// \param  addr  Address
/// \param  r     Select pair of outputs
/// \param  d     State
/// \return Basic accessory packet
constexpr auto
make_basic_accessory_packet(Address::value_type addr, bool r, bool d) {
  return make_basic_accessory_packet(
    {.value = addr, .type = Address::BasicAccessory}, r, d);
}

/// Make extended accessory packet
///
/// \param  addr      Address
/// \param  dddddddd  State
/// \return Extended accessory packet
constexpr auto make_extended_accessory_packet(Address addr, uint8_t dddddddd) {
  assert(addr.type == Address::ExtendedAccessory);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  *last++ = dddddddd;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make extended accessory packet
///
/// \param  addr      Address
/// \param  dddddddd  State
/// \return Extended accessory packet
constexpr auto make_extended_accessory_packet(Address::value_type addr,
                                              uint8_t dddddddd) {
  return make_extended_accessory_packet(
    {.value = addr, .type = Address::ExtendedAccessory}, dddddddd);
}

/// Make extended accessory packet
///
/// \param  addr    Address
/// \param  r       Select pair of outputs
/// \param  zzzzzzz Switch-on time
/// \return Extended accessory packet
constexpr auto
make_extended_accessory_packet(Address addr, bool r, uint8_t zzzzzzz) {
  return make_extended_accessory_packet(
    addr, static_cast<uint8_t>(r << 7u | zzzzzzz));
}

/// Make extended accessory packet
///
/// \param  addr    Address
/// \param  r       Select pair of outputs
/// \param  zzzzzzz Switch-on time
/// \return Extended accessory packet
constexpr auto make_extended_accessory_packet(Address::value_type addr,
                                              bool r,
                                              uint8_t zzzzzzz) {
  return make_extended_accessory_packet(
    {.value = addr, .type = Address::ExtendedAccessory}, r, zzzzzzz);
}

/// Make accessory NOP packet
///
/// \param  addr  Address
/// \return Accessory NOP packet
constexpr auto make_accessory_nop_packet(Address addr) {
  assert(addr.type == Address::BasicAccessory ||
         addr.type == Address::ExtendedAccessory);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address(addr, first)};
  packet[1uz] = static_cast<uint8_t>((packet[1uz] & 0b0111'0110) | 0b000'1000 |
                                     (addr.type == Address::ExtendedAccessory));
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make GET_DATA_START packet
///
/// \return GET_DATA_START packet
consteval auto make_get_data_start_packet() {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = 0b0000'0000u;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make GET_DATA_CONT packet
///
/// \return GET_DATA_CONT packet
consteval auto make_get_data_cont_packet() {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = 0b0000'0001u;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make SET_DATA packet
///
/// \param  bytes Bytes
/// \return SET_DATA packet
constexpr auto make_set_data_packet(std::span<uint8_t const> bytes) {
  assert(size(bytes) <= 11uz);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = 0b0000'0010u;
  last = std::copy(cbegin(bytes), cend(bytes), last);
  // Packet contains more than 6 bytes in total
  if (size(bytes) > 3uz) {
    *last = crc8(std::span{first, last});
    ++last;
  }
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make SET_DATA_END packet
///
/// \return SET_DATA_END packet
consteval auto make_set_data_end_packet() {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = 0b0000'0011u;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make SELECT packet
///
/// \param  manufacturer_id Manufacturer ID
/// \param  did             Unique ID
/// \return SELECT packet
constexpr auto make_select_read_shortinfo_packet(uint16_t manufacturer_id,
                                                 uint32_t did) {
  assert(manufacturer_id < smath::pow(2u, 12u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = static_cast<uint8_t>(0b1101'0000u | (manufacturer_id >> 8u));
  *last++ = static_cast<uint8_t>(manufacturer_id);
  last = uint32_2data(did, last);
  *last++ = 0b1111'1111u;
  *last = crc8(std::span{first, last});
  ++last;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make SELECT packet
///
/// \param  manufacturer_id Manufacturer ID
/// \param  did             Unique ID
/// \param  data_space      Number of data space
/// \param  cv_addr         CV address
/// \param  cv_count        Number of CVs requested
/// \return SELECT packet
constexpr auto make_select_read_block_packet(uint16_t manufacturer_id,
                                             uint32_t did,
                                             uint8_t data_space,
                                             uint32_t cv_addr = 0u,
                                             uint8_t cv_count = 0u) {
  assert(manufacturer_id < smath::pow(2u, 12u));
  assert(cv_addr < smath::pow(2u, 24u));
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = static_cast<uint8_t>(0b1101'0000u | (manufacturer_id >> 8u));
  *last++ = static_cast<uint8_t>(manufacturer_id);
  last = uint32_2data(did, last);
  *last++ = 0b1111'1110u;
  *last++ = data_space;
  if (data_space == 3u) last = uint32_2data(cv_addr << 8u | cv_count, last);
  *last = crc8(std::span{first, last});
  ++last;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make SELECT packet
///
/// \param  manufacturer_id Manufacturer ID
/// \param  did             Unique ID
/// \param  data_space      Number of data space
/// \param  data_space_size Size of data space
/// \return SELECT packet
constexpr auto make_select_write_block_packet(uint16_t manufacturer_id,
                                              uint32_t did,
                                              uint8_t data_space,
                                              uint16_t data_space_size) {
  assert(manufacturer_id < smath::pow(2u, 12u));
  assert(data_space < 8u);
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = static_cast<uint8_t>(0b1101'0000u | (manufacturer_id >> 8u));
  *last++ = static_cast<uint8_t>(manufacturer_id);
  last = uint32_2data(did, last);
  *last++ = 0b1111'1100u;
  *last++ = data_space;
  last = uint16_2data(data_space_size, last);
  *last = crc8(std::span{first, last});
  ++last;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Logon assign mode (RCN-218)
enum struct LogonAssignMode : uint8_t {
  Reserved = 0b00u | 0b01u,
  Permanent = 0b10u,
  Temporary = 0b11u,
};

/// Make LOGON_ASSIGN packet
///
/// \param  manufacturer_id Manufacturer ID
/// \param  did             Unique ID
/// \param  addr            Address
/// \param  bb              Logon assign mode
/// \return LOGON_ASSIGN packet
constexpr auto
make_logon_assign_packet(uint16_t manufacturer_id,
                         uint32_t did,
                         Address addr,
                         LogonAssignMode bb = LogonAssignMode::Temporary) {
  assert(manufacturer_id < smath::pow(2u, 12u));
  assert(addr.type == Address::BasicLoco ||        //
         addr.type == Address::ExtendedLoco ||     //
         addr.type == Address::BasicAccessory ||   //
         addr.type == Address::ExtendedAccessory); //
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = static_cast<uint8_t>(0b1110'0000u | (manufacturer_id >> 8u));
  *last++ = static_cast<uint8_t>(manufacturer_id);
  last = uint32_2data(did, last);
  last = encode_logon_address(addr, last);
  *(last - 2) =
    static_cast<uint8_t>(std::to_underlying(bb) << 6u | *(last - 2));
  *last = crc8(std::span{first, last});
  ++last;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Logon group (RCN-218)
enum struct LogonGroup : uint8_t {
  All = 0b00u,
  Loco = 0b01u,
  Acc = 0b10u,
  Now = 0b11u
};

/// Make LOGON_ENABLE packet
///
/// \param  gg          Logon group
/// \param  cid         Command station ID
/// \param  session_id  Session ID
/// \return LOGON_ENABLE packet
constexpr auto
make_logon_enable_packet(LogonGroup gg, uint16_t cid, uint8_t session_id) {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({254u, Address::AutomaticLogon}, first)};
  *last++ = static_cast<uint8_t>(0b1111'1100u | std::to_underlying(gg));
  last = uint16_2data(cid, last);
  *last++ = session_id;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

/// Make digital decoder - idle packet
///
/// \return Digital decoder - idle packet
constexpr auto make_idle_packet() {
  Packet packet{};
  auto first{begin(packet)};
  auto last{encode_address({255u, Address::Idle}, first)};
  *last++ = 0b0000'0000;
  *last = exor(std::span{first, last});
  packet.resize(static_cast<Packet::size_type>(++last - first));
  return packet;
}

} // namespace dcc
