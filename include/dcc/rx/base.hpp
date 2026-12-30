// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// Receive base
///
/// \file   dcc/rx/base.hpp
/// \author Vincent Hamp
/// \date   04/01/2022

#pragma once

#include <cassert>
#include <chrono>
#include <concepts>
#include <span>
#include <ztl/bits.hpp>
#include <ztl/inplace_deque.hpp>
#include "../bidi/acks.hpp"
#include "../bidi/channel.hpp"
#include "../bidi/datagram.hpp"
#include "../bidi/direction_status_byte.hpp"
#include "../bidi/kmh.hpp"
#include "../bidi/nak.hpp"
#include "../bidi/qos.hpp"
#include "../bidi/temperature.hpp"
#include "../bidi/track_voltage.hpp"
#include "../bidi/utility.hpp"
#include "../crc8.hpp"
#include "../direction.hpp"
#include "../instruction.hpp"
#include "../packet.hpp"
#include "../speed.hpp"
#include "../utility.hpp"
#include "addresses.hpp"
#include "async_readable.hpp"
#include "async_writable.hpp"
#include "backoff.hpp"
#include "decoder.hpp"
#include "east_west.hpp"
#include "timing.hpp"

namespace dcc::rx {

/// Base for receiving DCC
struct Base {
  /// Initialize
  void init(this Decoder auto&& self) {
    // Primary address
    auto const cv29{self.readCv(29u - 1u)};
    if (cv29 & ztl::mask<5u>) {
      std::array const cv17_cv18{self.readCv(17u - 1u), self.readCv(18u - 1u)};
      self._addrs.primary = decode_address(cv17_cv18);
    } else {
      auto const cv1{self.readCv(1u - 1u)};
      self._addrs.primary = decode_address(&cv1);
    }
    self._addrs.primary.reversed = cv29 & ztl::mask<0u>;
    assert(self._addrs.primary != 0u);

    // Consist address
    auto const cv19{self.readCv(19u - 1u)};
    auto const cv20{self.readCv(20u - 1u)};
    auto const consist_addr{100u * (cv20 & 0b0111'1111u) +
                            (cv19 & 0b0111'1111u)};
    self._addrs.consist = {static_cast<Address::value_type>(consist_addr),
                           consist_addr <= 127u ? Address::BasicLoco
                                                : Address::ExtendedLoco};
    self._addrs.consist.reversed = cv19 & ztl::mask<7u>;

    // Legacy exception for F0
    self._f0_exception = !(cv29 & ztl::mask<1u>);

    // Decoder lock
    auto const cv15{self.readCv(15u - 1u)};
    auto const cv16{self.readCv(16u - 1u)};
    self._cvs_locked = cv15 != cv16 && cv15 && cv16;

    // BiDi
    auto const bidi_enabled{static_cast<bool>(cv29 & ztl::mask<3u>)};
    auto const cv28{self.readCv(28u - 1u)};
    self._ch1_addr_enabled = bidi_enabled && (cv28 & ztl::mask<0u>);
    self._ch2_data_enabled = bidi_enabled && (cv28 & ztl::mask<1u>);
    self._ch2_consist_enabled = bidi_enabled && (cv20 & ztl::mask<7u>);

    // DCC-A
    self._dcca_enabled = bidi_enabled && (cv28 & ztl::mask<7u>);
    self._dcca_window_elapsed |= !self._dcca_enabled;

    // IDs
    // The "Manufacturer Unique Number" in the BiDi CV page is stored in
    // little-endian format; however, we read it into the array in big-endian
    // format to make it easier to compare with the bytes from a DCC packet
    // later on.
    self._ids.decoder = {self.readCv(65292u - 1u),
                         self.readCv(65291u - 1u),
                         self.readCv(65290u - 1u),
                         self.readCv(65289u - 1u)};
    self._ids.cs.front() = static_cast<decltype(_ids.cs)::value_type>(
      static_cast<uint32_t>(self.readCv(DCC_RX_LOGON_CID_CV_ADDRESS + 0u))
        << 8u |
      self.readCv(DCC_RX_LOGON_CID_CV_ADDRESS + 1u));
    self._ids.session.front() = self.readCv(DCC_RX_LOGON_SID_CV_ADDRESS);

    // Logon address and datagrams
    std::array const logon_addr_cvs{
      self.readCv(DCC_RX_LOGON_ADDRESS_CV_ADDRESS + 0u),
      self.readCv(DCC_RX_LOGON_ADDRESS_CV_ADDRESS + 1u)};
    self._addrs.logon = decode_address(logon_addr_cvs);
    self._datagrams.short_info =
      bidi::make_short_info_datagram(self._addrs.primary,
                                     63u,
                                     self.readCv(131073u - 1u),
                                     self.readCv(131074u - 1u));
    self._datagrams.decoder_state = bidi::make_app_decoder_state_datagram(
      0xFFu, 0u, self.readCv(131075u - 1u), self.readCv(131076u - 1u));

    // Initialization time point
    self._tps.init = std::chrono::system_clock::now();

    // Clear address related deques
    self._deques.logon.clear();
    self._deques.search.clear();
    self._deques.adr.clear();
  }

  /// Enable
  void enable() {
    if (_enabled) return;
    _enabled = true;
  }

  /// Disable
  void disable() {
    if (!_enabled) return;
    _enabled = false;
    reset();
  }

  /// Encoding of commands bit by bit
  ///
  /// \param  time  Time in µs
  void receive(this Decoder auto&& self, uint32_t time) {
    // Whatever we got, its not packet end anymore
    self._packet_end = false;

    // Count consecutive one bits to determine if preamble is valid
    auto const bit{time2bit(time)};
    bool const valid_preamble{self._counts.one_bit >=
                              DCC_RX_MIN_PREAMBLE_BITS * 2uz};
    self._counts.one_bit = bit == _1 ? (self._counts.one_bit + 1uz) : 0uz;

    // Reset if bit invalid
    if (bit == Invalid) return self.reset();

    // Alternate halfbit <-> bit
    if (self._state > Startbit && (self._is_halfbit = !self._is_halfbit))
      return;

    // Successfully received a bit
    switch (self._state) {
      case Preamble:
        if (bit) return;
        else if (valid_preamble) self._state = Startbit;
        else return self.reset();
        break;

      case Startbit:
        self._packets.current.clear();
        self._counts.bit = 0uz;
        self._is_halfbit = false;
        ++self._counts.preamble;
        self._state = Data;
        break;

      case Data:
        self._byte = static_cast<uint8_t>((self._byte << 1u) | bit);
        if (++self._counts.bit < CHAR_BIT) return;
        self._packets.current.push_back(self._byte);
        self._checksum = static_cast<uint8_t>(self._checksum ^ self._byte);
        self._counts.bit = self._byte = 0u;
        self._state = Endbit;
        break;

      case Endbit:
        if (!bit) {
          self._state = Data;
          return;
        }
        // Execute or push back valid packet
        else if (!self._checksum && size(self._packets.current) >= 3uz) {
          self._packet_end = true;
          ++self._counts.packet;
          self._addrs.received = decode_address(self._packets.current);
          self._instr = decode_instruction(self._packets.current);
          if (!self.executeHandlerMode() && !full(self._deques.packet))
            self._deques.packet.push_back(self._packets.current);
        }
        // Immediately clear received address and invalid packet
        else {
          self._addrs.received = {};
          self._packets.current.clear();
        }
        self.reset();
    }
  }

  /// Execute received commands
  ///
  /// \retval true  Queue command
  /// \retval false Don't queue command
  bool execute(this Decoder auto&& self) { return self.executeThreadMode(); }

  /// Service mode
  ///
  /// \retval true  Service mode active
  /// \retval false Operations mode active
  bool serviceMode() const { return _mode == Service; }

  /// MAN function
  ///
  /// \retval true  MAN function active
  /// \retval false MAN function inactive
  bool man() const { return _man; }

  /// Check if last received bit was a packet end
  ///
  /// \retval true  Last received bit was packet end
  /// \retval false Last received bit wasn't packet end
  bool packetEnd() const { return _packet_end; }

  /// Addresses
  ///
  /// \return Addresses
  Addresses const& addresses() const { return _addrs; }

  /// Quality of service
  ///
  /// \return Quality of service
  bidi::QoS qos() const { return bidi::QoS{_qos}; }

  /// Add app:dyn (ID7) dynamic variable to deque
  ///
  /// \param  dv    Dynamic variable
  /// \retval true  Dynamic variable added to deque
  /// \retval false Dynamic variable not added to deque
  bool appDyn(bidi::app::Dyn const& dv) {
    return !packetEnd() && dyn(dv.d, dv.x);
  }

  /// Get app:dyn deque size
  ///
  /// \return app:dyn deque size
  auto appDynSize() const { return size(_deques.dyn); }

  /// Start channel1 (12 bit payload)
  void biDiChannel1(this Decoder auto&& self) {
    if (!self.packetEnd()) return;
    switch (self._addrs.received.type) {
      case Address::BasicLoco: [[fallthrough]];
      case Address::ExtendedLoco: self.appAdr(); break;
      case Address::AutomaticLogon: self.appLogon(1u); break;
      default: break;
    }
  }

  /// Start channel2 (36 bit payload)
  void biDiChannel2(this Decoder auto&& self) {
    if (!self.packetEnd()) return;
    switch (self._addrs.received.type) {
      case Address::Broadcast: self.appSearch(); break;
      case Address::BasicLoco: [[fallthrough]];
      case Address::ExtendedLoco:
        // POM
        if (self._addrs.received == self._addrs.pom &&
            (!empty(self._deques.xpom) ||
             (!empty(self._deques.pom) &&
              (self._instr != Instruction::CvAccess ||
               self._packets.current == self._packets.pom))))
          !empty(self._deques.xpom) ? self.appXpom() : self.appPom();
        // Logon, primary or consist
        else if (self._addrs.received == (self._logon_state == Assigned
                                            ? self._addrs.logon
                                            : self._addrs.primary) ||
                 (self._addrs.received == self._addrs.consist &&
                  self._ch2_consist_enabled))
          !empty(self._deques.dyn) ? self.appDyn() : self.ack();
        break;
      case Address::AutomaticLogon: self.appLogon(2u); break;
      default: break;
    }
  }

protected:
  constexpr Base() = default;

private:
  /// Execute in handler mode (interrupt context)
  ///
  /// \retval true  Queue command
  /// \retval false Don't queue command
  bool executeHandlerMode(this Decoder auto&& self) {
    if (self._addrs.received.type == Address::AutomaticLogon)
      return self.executeOperations(
        self._addrs.received, self._packets.current, true);
    else return false;
  }

  /// Execute in thread mode
  ///
  /// \retval true  Queue command
  /// \retval false Don't queue command
  bool executeThreadMode(this Decoder auto&& self) {
    if (empty(self._deques.packet) || self.packetEnd()) return false;
    self.adr();
    self.updateQos();
    self.updateTimePoints();
    auto const& packet{self._deques.packet.front()};
    auto const addr{decode_address(packet)};
    if (self.serviceMode() ? self.executeService()
                           : self.executeOperations(addr, packet, false))
      self._deques.packet.pop_front();
    return (addr && (addr == self._addrs.primary ||   // Address is primary
                     addr == self._addrs.consist)) || // ... or consist
           self._logon_state >= Enabled ||            // ... or DCC-A
           self.serviceMode();                        // ... or service mode
  }

  /// Execute commands in operations mode
  ///
  /// \param  addr          Address
  /// \param  packet        Packet
  /// \param  handler_mode  Handler mode
  /// \retval true          Queue command
  /// \retval false         Don't queue command
  bool executeOperations(this Decoder auto&& self,
                         Address addr,
                         Packet const& packet,
                         bool handler_mode) {
    switch (addr.type) {
      case Address::Broadcast: [[fallthrough]];
      case Address::BasicLoco:
        return self.executeOperationsAddressed(
          addr, {cbegin(packet) + 1, cend(packet)});
      case Address::ExtendedLoco:
        return self.executeOperationsAddressed(
          addr, {cbegin(packet) + 2, cend(packet)});
      case Address::AutomaticLogon:
        if (size(packet) <= (6uz + sizeof(_checksum)) || !crc8(packet))
          return self.executeAutomaticLogon({cbegin(packet) + 1, cend(packet)},
                                            handler_mode);
        [[fallthrough]];
      default: return true;
    }
  }

  /// Execute commands in service mode
  ///
  /// \retval true
  bool executeService(this Decoder auto&& self) {
    // Count own equal packets (required for CV access)
    self.countOwnEqualPackets();

    // Reset
    if (auto const& packet{self._deques.packet.front()}; !packet[0uz])
      ;
    // Exit
    else if ((packet[0uz] & 0xF0u) != 0b0111'0000u) self.serviceMode(false);
    // Register mode
    else if (size(packet) == 3uz)
      self.registerMode({cbegin(packet), cend(packet)});
    // CV access
    else if (size(packet) == 4uz && self._counts.equal_packets == 2uz)
      self.executeCvAccessLong({.value = 0u, .type = Address::UnknownService},
                               {cbegin(packet), cend(packet)});

    return true;
  }

  /// Execute addressed commands
  ///
  /// \param  addr  Address
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeOperationsAddressed(this Decoder auto&& self,
                                  Address addr,
                                  std::span<uint8_t const> bytes) {
    // Address check
    // - Broadcast address passes through
    // - Non-broadcast addresses ignored while DCC-A window hasn't elapsed
    // - Afterward only relevant addresses pass through
    if (!(addr.type == Address::Broadcast ||
          (self._dcca_window_elapsed &&
           ((self._logon_state == Disabled &&
             (addr == self._addrs.primary || addr == self._addrs.consist)) ||
            (self._logon_state == Assigned && addr == self._addrs.logon)))))
      return true;

    // Count own equal packets (required for CV access)
    self.countOwnEqualPackets();

    switch (decode_instruction(bytes)) {
      case Instruction::DecoderControl:
        if (!addr && !bytes[0uz]) {
          self.serviceMode(true);
          return true;
        } else return self.executeDecoderControl(bytes);
      case Instruction::ConsistControl:
        return self.executeConsistControl(bytes);
      case Instruction::AdvancedOperations:
        return self.executeAdvancedOperations(addr, bytes);
      case Instruction::SpeedDirection:
        return self.executeSpeedDirection(addr, bytes);
      case Instruction::FunctionGroup:
        return self.executeFunctionGroup(addr, bytes);
      case Instruction::FeatureExpansion:
        return self.executeFeatureExpansion(addr, bytes);
      case Instruction::CvAccess: return self.executeCvAccess(addr, bytes);
      default: return true;
    }
  }

  /// Execute automatic logon
  ///
  /// \param  bytes         Raw bytes
  /// \param  handler_mode  Handler mode
  /// \retval true          Queue command
  /// \retval false         Don't queue command
  bool executeAutomaticLogon(this Decoder auto&& self,
                             std::span<uint8_t const> bytes,
                             bool handler_mode) {
    if (self._dcca_enabled) switch (bytes[0uz] & 0xF0u) {
        case 0b1111'0000u: return self.executeLogonEnable(bytes, handler_mode);
        case 0b1101'0000u: return self.executeLogonSelect(bytes, handler_mode);
        case 0b1110'0000u: return self.executeLogonAssign(bytes, handler_mode);
      }
    return true;
  }

  /// Execute decoder control
  ///
  /// \retval true
  bool executeDecoderControl(std::span<uint8_t const>) const {
    /// \todo
    /*
    switch (bytes[0uz]) {
      // Set advanced addressing
      case 0b0000'1010u: break;
      case 0b0000'1011u: break;
    }
    */
    return true;
  }

  /// Execute consist control
  ///
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeConsistControl(this Decoder auto&& self,
                             std::span<uint8_t const> bytes) {
    if (size(bytes) != 2uz + sizeof(_checksum)) return true;

    switch (bytes[0uz] & 0x0Fu) {
      case 0b0000'0010u: [[fallthrough]];
      case 0b0000'0011u:
        if (!(bytes[1uz] & ztl::mask<7u>) &&
            self._counts.equal_packets == !DCC_STANDARD_COMPLIANCE + 1uz)
          self.cvWrite(19u - 1u,
                       static_cast<uint8_t>(bytes[0uz] << 7u | bytes[1uz]));
        break;
      default: return true;
    }

    return true;
  }

  /// Execute advanced operations
  ///
  /// \param  addr  Address
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeAdvancedOperations(this Decoder auto&& self,
                                 Address addr,
                                 std::span<uint8_t const> bytes) {
    switch (bytes[0uz]) {
      // Speed, direction and function
      case 0b0011'1100u:
        if (size(bytes) < 3uz + sizeof(_checksum)) return true;
        // F7-F0
        if (size(bytes) > 3uz)
          self.function(
            addr, 0xFFu << 0u, static_cast<uint32_t>(bytes[2uz]) << 0u);
        // F15-F8
        if (size(bytes) > 4uz)
          self.function(
            addr, 0xFFu << 8u, static_cast<uint32_t>(bytes[3uz]) << 8u);
        // F23-F16
        if (size(bytes) > 5uz)
          self.function(
            addr, 0xFFu << 16u, static_cast<uint32_t>(bytes[4uz]) << 16u);
        // F31-F24
        if (size(bytes) > 6uz)
          self.function(
            addr, 0xFFu << 0u, static_cast<uint32_t>(bytes[5uz]) << 24u);
        // Adjust length before fallthrough
        bytes = bytes.subspan<0uz, 2uz + sizeof(_checksum)>();
        [[fallthrough]];

      // 126 speed steps
      case 0b0011'1111u: {
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        auto const dir{static_cast<bool>(bytes[1uz] & ztl::mask<7u>)};
        auto const speed{scale_speed<126>(decode_rggggggg(bytes[1uz]))};
        self.directionSpeed(addr, dir, speed);
        break;
      }

      // Special operating modes
      case 0b0011'1110u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        self._man = bytes[1uz] & ztl::mask<7u>;
        if constexpr (EastWest<decltype(self)>) {
          if (bytes[1uz] & ztl::mask<6u>) // East
            self.eastWestDirection(addr, East);
          else if (bytes[1uz] & ztl::mask<5u>) // West
            self.eastWestDirection(addr, West);
          else // Neither
            self.eastWestDirection(addr, std::nullopt);
        }
        break;

      // Analog function group
      case 0b0011'1101u:
        if (size(bytes) != 3uz + sizeof(_checksum)) return true;
        self.analogFunction(addr, bytes[1uz], bytes[2uz]);
        break;
    }

    return true;
  }

  /// Execute speed and direction
  ///
  /// \param  addr  Address
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeSpeedDirection(this Decoder auto&& self,
                             Address addr,
                             std::span<uint8_t const> bytes) {
    if (size(bytes) != 1uz + sizeof(_checksum)) return true;

    auto const dir{static_cast<bool>(bytes[0uz] & ztl::mask<5u>)};
    int32_t speed{};

    // 14 speed steps
    if (self._f0_exception) {
      speed = scale_speed<14>(decode_rggggg(bytes[0uz], false));
      // F0
      if (addr) {
        constexpr auto mask{ztl::mask<0u>};
        auto const state{bytes[0uz] & ztl::mask<4u> ? ztl::mask<0u> : 0u};
        self.function(addr, mask, state);
      }
    }
    // 28 speed steps
    else
      speed = scale_speed<28>(decode_rggggg(bytes[0uz], true));

    self.directionSpeed(addr, dir, speed);

    return true;
  }

  /// Execute function group
  ///
  /// This function receives the function output states for F0-F12 in three
  /// different sets. The command is one byte long.
  ///
  /// \param  addr  Address
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeFunctionGroup(this Decoder auto&& self,
                            Address addr,
                            std::span<uint8_t const> bytes) {
    if (size(bytes) != 1uz + sizeof(_checksum)) return true;

    uint32_t mask{};
    uint32_t state{};

    switch (bytes[0uz] & 0xF0u) {
      case 0b1000'0000u: [[fallthrough]];
      case 0b1001'0000u:
        // x-x-x-F0-F4-F3-F2-F1
        mask = self._f0_exception ? ztl::mask<4u, 3u, 2u, 1u>
                                  : ztl::mask<4u, 3u, 2u, 1u, 0u>;
        state = (bytes[0uz] & 0xFu) << 1u | (bytes[0uz] & ztl::mask<4u>) >> 4u;
        break;

      case 0b1010'0000u:
        // x-x-x-x-F12-F11-F10-F9
        mask = ztl::mask<12u, 11u, 10u, 9u>;
        state = (bytes[0uz] & 0x0Fu) << 9u;
        break;

      case 0b1011'0000u:
        // x-x-x-x-F8-F7-F6-F5
        mask = ztl::mask<8u, 7u, 6u, 5u>;
        state = (bytes[0uz] & 0x0Fu) << 5u;
        break;
    }

    self.function(addr, mask, state);

    return true;
  }

  /// Execute feature expansion
  ///
  /// This function is responsible to handle the binary state control, the
  /// rest of the function outputs (F13-28) and the time commands.
  ///
  /// \param  addr  Address
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeFeatureExpansion(this Decoder auto&& self,
                               Address addr,
                               std::span<uint8_t const> bytes) {
    switch (bytes[0uz]) {
      // Binary state control instruction long form (3 bytes)
      case 0b1100'0000u: [[fallthrough]];
      // Binary state control instruction short form (2 bytes)
      case 0b1101'1101u: {
        if (size(bytes) != 3uz + sizeof(_checksum) &&
            size(bytes) != 2uz + sizeof(_checksum))
          return true;
        auto const bin_addr{
          static_cast<uint16_t>((size(bytes) == 3uz + sizeof(_checksum)
                                   ? (static_cast<uint32_t>(bytes[2uz]) << 7u)
                                   : 0u) |
                                (bytes[1uz] & 0b0111'1111u))};
        auto const state{static_cast<bool>(bytes[1uz] & ztl::mask<7u>)};
        if (bin_addr == 2u && !state) self.trackSearch();
        self.binaryState(addr, bin_addr, state);
        break;
      }

      // Time (4 bytes)
      case 0b1100'0001u:
        if (size(bytes) != 4uz + sizeof(_checksum)) return true;
        self.time(bytes);
        break;

      // System time (3 bytes)
      case 0b1100'0010u:
        if (size(bytes) != 3uz + sizeof(_checksum)) return true;
        /// \todo
        break;

      // Command station properties (4 bytes)
      case 0b1100'0011u:
        if (size(bytes) != 4uz + sizeof(_checksum)) return true;
        /// \todo
        break;

      // F20-F19-F18-F17-F16-F15-F14-F13
      case 0b1101'1110u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        self.function(addr,
                      ztl::mask<20u, 19u, 18u, 17u, 16u, 15u, 14u, 13u>,
                      static_cast<uint32_t>(bytes[1uz]) << 13u);
        break;

      // F28-F27-F26-F25-F24-F23-F22-F21
      case 0b1101'1111u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        self.function(addr,
                      ztl::mask<28u, 27u, 26u, 25u, 24u, 23u, 22u, 21u>,
                      static_cast<uint32_t>(bytes[1uz]) << 21u);
        break;

      // F36-F35-F34-F33-F32-F31-F30-F29
      case 0b1101'1000u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        break;

      // F44-F43-F42-F41-F40-F39-F38-F37
      case 0b1101'1001u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        break;

      // F52-F51-F50-F49-F48-F47-F46-F45
      case 0b1101'1010u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        break;

      // F60-F59-F58-F57-F56-F55-F54-F53
      case 0b1101'1011u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        break;

      // F68-F67-F66-F65-F64-F63-F62-F61 (>F63 not supported)
      case 0b1101'1100u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        break;
    }

    return true;
  }

  /// Execute CV access
  ///
  /// \param  addr  Address
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeCvAccess(this Decoder auto&& self,
                       Address addr,
                       std::span<uint8_t const> bytes) {
    return bytes[0uz] & ztl::mask<4u> ? self.executeCvAccessShort(addr, bytes)
                                      : self.executeCvAccessLong(addr, bytes);
  }

  /// Execute CV access - long form
  ///
  /// \param  addr  Address
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeCvAccessLong(this Decoder auto&& self,
                           Address addr,
                           std::span<uint8_t const> bytes) {
    if (size(bytes) < 3uz + sizeof(_checksum) ||
        size(bytes) > 8uz + sizeof(_checksum) ||
        (addr && addr == self._addrs.consist))
      return true;

    // Store address
    self._addrs.pom = addr;

    // Store packet (app:pom only)
    if (self._packets.pom != self._deques.packet.front()) {
      self._deques.pom.clear();
      self._packets.pom = self._deques.packet.front();
    }

    // Type
    auto const kk{bytes[0uz] >> 2u & 0b11u};

    // POM
    if (size(bytes) == 3uz + sizeof(_checksum)) {
      uint32_t const cv_addr{(bytes[0uz] & 0b11u) << 8u | bytes[1uz]};

      switch (kk) {
        // Reserved
        case 0b00u: break;

        // Verify byte
        case 0b01u: self.cvVerify(cv_addr, bytes[2uz]); break;

        // Write byte
        case 0b11u:
          // Write once
          if (self._counts.equal_packets == 2uz)
            self.cvWrite(cv_addr, bytes[2uz]);
          // ...otherwise just verify
          else if (self._counts.equal_packets > 2uz)
            self.cvVerify(cv_addr, bytes[2uz]);
          break;

        // Bit manipulation
        case 0b10u: {
          auto const pos{bytes[2uz] & 0b111u};
          auto const bit{static_cast<bool>(bytes[2uz] & ztl::mask<3u>)};
          if (!(bytes[2uz] & ztl::mask<4u>) || self._counts.equal_packets > 2uz)
            self.cvVerify(cv_addr, bit, pos);
          else if (self._counts.equal_packets == 2uz)
            self.cvWrite(cv_addr, bit, pos);
          break;
        }
      }
    }
    // XPOM
    else {
      auto const ss{static_cast<uint8_t>(bytes[0uz] & 0b11u)};

      // Already in deque
      if (std::ranges::any_of(self._deques.xpom, [ss](auto const& dg) {
            return ((bidi::detail::decode_lut[dg[0uz]] >> 2u) & 0b11u) == ss;
          }))
        return true;

      uint32_t const cv_addr{static_cast<uint32_t>(bytes[1uz]) << 16u |
                             static_cast<uint32_t>(bytes[2uz]) << 8u |
                             static_cast<uint32_t>(bytes[3uz]) << 0u};

      switch (kk) {
        // Reserved
        case 0b00u: break;

        // Verify bytes
        case 0b01u:
          if (self._counts.equal_packets == 1uz) self.xpomVerify(ss, cv_addr);
          break;

        // Write byte(s)
        case 0b11u:
          if (self._counts.equal_packets == 2uz)
            self.xpomWrite(
              ss, cv_addr, bytes.subspan(4uz, size(bytes) - 4uz - 1uz));
          break;

        // Bit manipulation
        case 0b10u: {
          if (self._counts.equal_packets == 2uz)
            self.xpomWrite(ss,
                           cv_addr,
                           static_cast<bool>(bytes[4uz] & ztl::mask<3u>),
                           bytes[4uz] & 0b111u);
          break;
        }
      }
    }

    return true;
  }

  /// Execute CV access - short form
  ///
  /// \param  addr  Address
  /// \param  bytes Raw bytes
  /// \retval true
  bool executeCvAccessShort(this Decoder auto&& self,
                            Address addr,
                            std::span<uint8_t const> bytes) {
    if (addr && addr == self._addrs.consist) return true;

    // Store address
    self._addrs.pom = addr;

    // Store packet (app:pom only)
    if (self._packets.pom != self._deques.packet.front()) {
      self._deques.pom.clear();
      self._packets.pom = self._deques.packet.front();
    }

    // Type
    auto const kkkk{bytes[0uz] & 0x0Fu};

    switch (kkkk) {
      // Not available for use
      case 0b0000u: break;

      // Acceleration adjustment (CV23)
      case 0b0010u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        else if (self._counts.equal_packets == !DCC_STANDARD_COMPLIANCE + 1uz)
          self.cvWrite(23u - 1u, bytes[1uz]);
        break;

      // Deceleration adjustment (CV24)
      case 0b0011u:
        if (size(bytes) != 2uz + sizeof(_checksum)) return true;
        else if (self._counts.equal_packets == !DCC_STANDARD_COMPLIANCE + 1uz)
          self.cvWrite(24u - 1u, bytes[1uz]);
        break;

      // Extended address (CV17 and CV18)
      case 0b0100u:
        if (size(bytes) != 3uz + sizeof(_checksum)) return true;
        else if (self._counts.equal_packets == 2uz)
          self.cvWrite(17u - 1u,
                       static_cast<uint8_t>(0b1100'0000u | bytes[1uz]),
                       18u - 1u,
                       bytes[2uz]);
        break;

      // Index high and index low (CV31 and CV32)
      case 0b0101u:
        if (size(bytes) != 3uz + sizeof(_checksum)) return true;
        else if (self._counts.equal_packets == 2uz)
          self.cvWrite(31u - 1u, bytes[1uz], 32u - 1u, bytes[2uz]);
        break;

      // Consist address (CV19 and CV20)
      case 0b0110u:
        if (size(bytes) != 3uz + sizeof(_checksum)) return true;
        else if (self._counts.equal_packets == 2uz)
          self.cvWrite(19u - 1u, bytes[1uz], 20u - 1u, bytes[2uz]);
        break;

      // Reserved
      case 0b1001u: break;
    }

    return true;
  }

  /// Execute logon enable
  ///
  /// \param  bytes         Raw bytes
  /// \param  handler_mode  Handler mode
  /// \retval true          Queue command
  /// \retval false         Don't queue command
  bool executeLogonEnable(this Decoder auto&& self,
                          std::span<uint8_t const> bytes,
                          bool handler_mode) {
    if (size(bytes) != 4uz + sizeof(_checksum)) return true;
    else self._deques.logon.clear();

    // In thread mode check for assignment
    if (!handler_mode) {
      self.logonStore();
      return true;
    }

    auto const cid{data2uint16(&bytes[1uz])};
    auto const sid{bytes[3uz]};

    // Already got selected and CID/SID didn't change
    if (self._logon_state >= Selected && self._ids.cs.back() == cid &&
        self._ids.session.back() == sid)
      return true;

    // Store new CID and SID
    self._ids.cs.back() = cid;
    self._ids.session.back() = sid;

    // Skip logon if
    // - CIDs are equal and
    // - SIDs are equal if not yet assigned or
    // - difference between SIDs is <=1 if already assigned
    if (self._ids.cs.back() == self._ids.cs.front() &&
        static_cast<uint8_t>(self._ids.session.back() -
                             self._ids.session.front()) <=
          (self._logon_state == Assigned)) {
      self._logon_state = Assigned;
      return false; // Keep packet for storing assignment
    }
    // ...otherwise force new logon
    else {
      self._logon_state = Enabled;
      self._addrs.logon = {};
    }

    switch ([[maybe_unused]] auto const gg{
      static_cast<LogonGroup>(bytes[0uz] & 0b11u)}) {
      case LogonGroup::All: [[fallthrough]]; // All decoders
      case LogonGroup::Loco: break;          // Loco decoders
      case LogonGroup::Acc: return true;     // Accessory decoder
      case LogonGroup::Now: self._backoffs.logon.now(); break; // No backoff
    }

    if (self._backoffs.logon) return true;
    self._deques.logon.push_back(bidi::make_app_decoder_unique_datagram(
      DCC_MANUFACTURER_ID,
      static_cast<uint32_t>(self._ids.decoder[0uz]) << 24u |
        static_cast<uint32_t>(self._ids.decoder[1uz]) << 16u |
        static_cast<uint32_t>(self._ids.decoder[2uz]) << 8u |
        static_cast<uint32_t>(self._ids.decoder[3uz]) << 0u));

    // Indicate error by toggling F0
    if (++self._counts.decoder_unique >= 4uz)
      // true - false - true - false - false - false - false - false
      self.function(
        self._addrs.primary,
        ztl::mask<0u>,
        ((0x05u >> ((self._counts.decoder_unique - 4u) & 7u)) & 1u) != 0u);

    return true;
  }

  /// Execute logon select
  ///
  /// \param  bytes         Raw bytes
  /// \param  handler_mode  Handler mode
  /// \retval true          Queue command
  /// \retval false         Don't queue command
  bool executeLogonSelect(this Decoder auto&& self,
                          std::span<uint8_t const> bytes,
                          bool handler_mode) {
    if (size(bytes) != 7uz + sizeof(_checksum) + sizeof(_checksum) &&
        size(bytes) != 8uz + sizeof(_checksum) + sizeof(_checksum) &&
        size(bytes) != 12uz + sizeof(_checksum) + sizeof(_checksum))
      return true;
    else self._deques.logon.clear();

    if (auto const did{bytes.subspan<2uz, sizeof(uint32_t)>()};
        !std::ranges::equal(did, self._ids.decoder))
      return true;

    // Accept select
    if (self._logon_state >= Enabled) {
      self._logon_state = std::max(self._logon_state, Selected);

      switch (bytes[6uz]) {
        // ShortInfo
        case 0b1111'1111u:
          self._deques.logon.push_back(self._datagrams.short_info);
          return true;

        // Read block
        case 0b1111'1110u:
          // In thread mode read data space
          if (!handler_mode) {
            self.dataSpaceRead(bytes);
            return true;
          }
          // ... in handler mode just acknowledge
          else if (bytes[7uz] < 8uz) {
            self._deques.logon.push_back({bidi::acks[0uz],
                                          bidi::acks[0uz],
                                          bidi::acks[0uz],
                                          bidi::acks[0uz],
                                          bidi::acks[0uz],
                                          bidi::acks[0uz],
                                          bidi::acks[0uz],
                                          bidi::acks[0uz]});
            return false;
          }
          break;

        // Write block
        case 0b1111'1100u: break;

        // Set decoder internal status
        case 0b1111'1011u: break;

        // Reserved
        default: break;
      }
    }

    // Not supported
    self._deques.logon.push_back({bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak});
    return true;
  }

  /// Execute logon assign
  ///
  /// \param  bytes         Raw bytes
  /// \param  handler_mode  Handler mode
  /// \retval true          Queue command
  /// \retval false         Don't queue command
  bool executeLogonAssign(this Decoder auto&& self,
                          std::span<uint8_t const> bytes,
                          bool handler_mode) {
    if (size(bytes) != 8uz + sizeof(_checksum) + sizeof(_checksum)) return true;
    else self._deques.logon.clear();

    if (auto const did{bytes.subspan<2uz, sizeof(uint32_t)>()};
        !std::ranges::equal(did, self._ids.decoder))
      return true;

    // In thread mode check for assignment
    if (!handler_mode) {
      self.logonStore();
      return true;
    }

    auto const bb{static_cast<LogonAssignMode>(bytes[6uz] >> 6u)};
    auto const addr{decode_logon_address(cbegin(bytes) + 6)};

    // Ignore reserved assign modes
    if (bb < LogonAssignMode::Permanent) return true;
    // Accept assign
    else if (self._logon_state >= Enabled &&
             (addr.type == Address::BasicLoco ||
              addr.type == Address::ExtendedLoco)) {
      self._logon_state = Assigned;
      self._addrs.consist = 0u;
      self._addrs.logon = addr;

      // ... and make it permanent
      if (bb == LogonAssignMode::Permanent && addr) self._addrs.primary = addr;
      self._deques.logon.push_back(self._datagrams.decoder_state);

      // Keep packet for storing assignment
      return false;
    }

    // Not supported
    self._deques.logon.push_back({bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak,
                                  bidi::nak});
    return true;
  }

  /// CV bit and byte verify
  ///
  /// \param  cv_addr CV address
  /// \param  ts...   CV bit and bit position or value
  void cvVerify(this Decoder auto&& self,
                uint32_t cv_addr,
                std::unsigned_integral auto... ts) {
    if (self._cvs_locked) return;
    self.cvVerifyImpl(cv_addr, ts...);
  }

  /// CV bit verify
  ///
  /// \param  cv_addr CV address
  /// \param  bit     CV bit
  /// \param  pos     CV bit position
  void cvVerifyImpl(this Decoder auto&& self,
                    uint32_t cv_addr,
                    bool bit,
                    uint32_t pos) {
    if ((bit == self.readCv(cv_addr, bit, pos)) && self.serviceMode())
      self.serviceAck();
  }

  /// CV byte verify
  ///
  /// \param  cv_addr CV address
  /// \param  byte    CV value
  void
  cvVerifyImpl(this Decoder auto&& self, uint32_t cv_addr, uint8_t byte = 0u) {
    auto const cb{[&self, byte](uint8_t read_byte) {
      if (!self.serviceMode()) self.pom(read_byte);
      else if (byte == read_byte) self.serviceAck();
    }};
    if (self.serviceMode() || !AsyncReadable<decltype(self)>)
      std::invoke(cb, self.readCv(cv_addr, byte));
    else if constexpr (AsyncReadable<decltype(self)>)
      self.readCv(cv_addr, byte, cb);
  }

  /// CV bit and byte write
  ///
  /// \param  cv_addr CV address
  /// \param  ts...   CV bit and bit position or value
  void cvWrite(this Decoder auto&& self,
               uint32_t cv_addr,
               std::unsigned_integral auto... ts) {
    if (self._cvs_locked && cv_addr != 15u - 1u) return;
    self.cvWriteImpl(cv_addr, ts...);
  }

  /// CV bit write
  ///
  /// \param  cv_addr CV address
  /// \param  bit     CV bit
  /// \param  pos     CV bit position
  void cvWriteImpl(this Decoder auto&& self,
                   uint32_t cv_addr,
                   bool bit,
                   uint32_t pos) {
    auto const cb{[&self, cv_addr, bit](bool read_bit) {
      if (!self.serviceMode()) self.cvVerifyImpl(cv_addr);
      else if (bit == read_bit) self.serviceAck();
      self.pomInit(cv_addr);
    }};
    if (self.serviceMode() || !AsyncWritable<decltype(self)>)
      std::invoke(cb, self.writeCv(cv_addr, bit, pos));
    else if constexpr (AsyncWritable<decltype(self)>)
      self.writeCv(cv_addr, bit, pos, cb);
  }

  /// CV byte write
  ///
  /// \param  cv_addr CV address
  /// \param  byte    CV value
  void cvWriteImpl(this Decoder auto&& self, uint32_t cv_addr, uint8_t byte) {
    auto const cb{[&self, cv_addr, byte](uint8_t read_byte) {
      if (!self.serviceMode()) self.pom(read_byte);
      else if (byte == read_byte) self.serviceAck();
      self.pomInit(cv_addr);
    }};
    if (self.serviceMode() || !AsyncWritable<decltype(self)>)
      std::invoke(cb, self.writeCv(cv_addr, byte));
    else if constexpr (AsyncWritable<decltype(self)>)
      self.writeCv(cv_addr, byte, cb);
  }

  /// CV two bytes write
  ///
  /// \param  cv_addr0  CV address of first byte
  /// \param  byte0     CV value of first byte
  /// \param  cv_addr1  CV address of second byte
  /// \param  byte1     CV value of second byte
  void cvWriteImpl(this Decoder auto&& self,
                   uint32_t cv_addr0,
                   uint8_t byte0,
                   uint32_t cv_addr1,
                   uint8_t byte1) {
    self.pom(self.writeCv(cv_addr0, byte0), self.writeCv(cv_addr1, byte1));
    if (cv_addr0 == 17u - 1u && cv_addr1 == 18u - 1u)
      self.cvWriteImpl(29u - 1u, true, 5u);
  }

  /// XPOM bytes verify
  ///
  /// \param  ss      Sequence number
  /// \param  cv_addr CV address
  void xpomVerify(this Decoder auto&& self, uint8_t ss, uint32_t cv_addr) {
    if (self._cvs_locked) return;
    self.xpomVerifyImpl(ss, cv_addr);
  }

  /// XPOM bytes verify
  ///
  /// \param  ss      Sequence number
  /// \param  cv_addr CV address
  void xpomVerifyImpl(this Decoder auto&& self, uint8_t ss, uint32_t cv_addr) {
    auto const cb{[&self, ss](std::array<uint8_t, 4uz> read_bytes) {
      self.xpom(ss, read_bytes);
    }};
    if constexpr (!AsyncReadable<decltype(self)>)
      std::invoke(cb, self.readCvs(cv_addr));
    else if constexpr (AsyncReadable<decltype(self)>) self.readCvs(cv_addr, cb);
  }

  /// XPOM bit and byte write
  ///
  /// \param  ss      Sequence number
  /// \param  cv_addr CV address
  /// \param  ts...   CV bit and bit position or values
  void xpomWrite(this Decoder auto&& self,
                 uint8_t ss,
                 uint32_t cv_addr,
                 auto... ts) {
    if (self._cvs_locked && cv_addr != 15u - 1u) return;
    self.xpomWriteImpl(ss, cv_addr, ts...);
  }

  /// XPOM bit write
  ///
  /// \param  ss      Sequence number
  /// \param  cv_addr CV address
  /// \param  bit     CV bit
  /// \param  pos     CV bit position
  void xpomWriteImpl(this Decoder auto&& self,
                     uint8_t ss,
                     uint32_t cv_addr,
                     bool bit,
                     uint32_t pos) {
    // This is such a stupid edge case... let's write that bit synchronously
    self.writeCv(cv_addr, bit, pos);
    // ... then update init
    self.pomInit(cv_addr);
    // ... and then defer to an XPOM verify
    self.xpomVerifyImpl(ss, cv_addr);
  }

  /// XPOM bytes write
  ///
  /// \param  ss      Sequence number
  /// \param  cv_addr CV address
  /// \param  bytes   CV values
  void xpomWriteImpl(this Decoder auto&& self,
                     uint8_t ss,
                     uint32_t cv_addr,
                     std::span<uint8_t const> bytes) {
    auto const cb{[&self, ss, cv_addr](std::array<uint8_t, 4uz> read_bytes) {
      self.xpom(ss, read_bytes);
      self.xpomInit(cv_addr);
    }};
    if constexpr (!AsyncWritable<decltype(self)>)
      std::invoke(cb, self.writeCvs(cv_addr, bytes));
    else if constexpr (AsyncWritable<decltype(self)>)
      self.writeCvs(cv_addr, bytes, cb);
  }

  /// Data space read
  ///
  /// \param  bytes Raw bytes
  void dataSpaceRead(this Decoder auto&& self, std::span<uint8_t const> bytes) {
    static constexpr std::array data_space_sizes{
      31uz,                      // Extended capabilities
      32uz,                      // SpaceInfo
      28uz,                      // ShortGUI
      255uz,                     // CV-Read
      256uz,                     // Icons
      63uz + 63uz,               // Long name
      41uz + 41uz + 21uz + 21uz, // Product information
      16uz + 16uz + 92uz};       // Vehicle-specific information

    uint8_t const data_space{bytes[7uz]};
    assert(data_space < 8u &&
           (data_space != 3u ||
            size(bytes) == 12uz + sizeof(_checksum) + sizeof(_checksum)));
    uint32_t const cv_addr{data_space == 3u
                             ? static_cast<uint32_t>(bytes[8uz]) << 16u |
                                 static_cast<uint32_t>(bytes[9uz]) << 8u |
                                 static_cast<uint32_t>(bytes[10uz]) << 0u
                             : 2u * smath::pow(256u, 2u) + data_space * 256u};

    // Data space size and count
    size_t const data_space_size{
      data_space == 3u ? bytes[11uz] : data_space_sizes[data_space]};
    size_t data_count{};

    // Block size and count
    size_t block_size{std::min<size_t>(31uz, data_space_size)};
    size_t block_count{};

    // Datagram and count
    std::array<uint8_t, 6uz> datagram{};
    size_t datagram_count{};

    // CRC
    uint8_t crc;

    while (data_space_size) {
      uint8_t byte;

      // Header
      if (!block_count) {
        byte =
          static_cast<uint8_t>((data_count ? ztl::mask<5u> : 0u) | block_size);
        crc = crc8(byte ^ data_space); // Data space index is initial value
      }
      // Data
      else if (block_count <= block_size) {
        byte = self.readCv(cv_addr + static_cast<uint32_t>(data_count++));
        crc = crc8(byte ^ crc);
      }
      // CRC
      else
        byte = crc;

      datagram[datagram_count++] = byte;
      ++block_count;

      // Datagram done
      if (datagram_count == size(datagram)) {
        self._deques.logon.push_back(
          bidi::make_app_get_data_datagram(datagram));
        datagram_count = 0uz;
        datagram = {};
      }

      // Block done
      if (block_count == 1uz + block_size + 1uz) {
        if (data_count == data_space_size) break;
        block_size = std::min<size_t>(31uz, data_space_size - data_count);
        block_count = 0uz;
      }
    }

    // Header & CRC only for special starting block
    if (!block_size) {
      assert(!datagram_count);
      datagram[datagram_count++] = 0u;
      datagram[datagram_count++] = crc8(0u ^ data_space);
    }
    // ... or continuation block
    else if (block_size == 31uz) {
      assert(datagram_count <= size(datagram) - 2uz);
      datagram[datagram_count++] = ztl::mask<5u>;
      datagram[datagram_count++] = crc8(ztl::mask<5u> ^ data_space);
    }

    // Residual
    if (datagram_count)
      self._deques.logon.push_back(bidi::make_app_get_data_datagram(datagram));
  }

  /// Register mode
  ///
  /// \param  bytes Raw bytes
  void registerMode(this Decoder auto&& self, std::span<uint8_t const> bytes) {
    switch (auto const w{bytes[0uz] & 0b1000u}, reg{bytes[0uz] & 0b111u}; reg) {
      case 0u: [[fallthrough]];
      case 1u: [[fallthrough]];
      case 2u: [[fallthrough]];
      case 3u: {
        auto const i{self._index_reg * 4u - (4u - reg)};
        w ? self.cvWrite(i, bytes[1uz]) : self.cvVerify(i, bytes[1uz]);
        break;
      }
      // CV29
      case 4u:
        w ? self.cvWrite(29u - 1u, bytes[1uz])
          : self.cvVerify(29u - 1u, bytes[1uz]);
        break;
      // Index register
      case 5u:
        if (w) self._index_reg = bytes[1uz];
        else if (self._index_reg == bytes[1uz]) self.serviceAck();
        break;
      // CV7
      case 6u: [[fallthrough]];
      // CV8
      case 7u:
        w ? self.cvWrite(reg, bytes[1uz]) : self.cvVerify(reg, bytes[1uz]);
        break;
    }
  }

  /// Time
  void time(std::span<uint8_t const>) const {
    /// \todo
  }

  /// Set direction and speed
  ///
  /// \param  addr  Address
  /// \param  dir   Direction
  /// \param  speed Speed
  void directionSpeed(this Decoder auto&& self,
                      Address addr,
                      bool dir,
                      int32_t speed) {
    // Ignore direction on broadcast
    if (addr) {
      auto const reversed{addr == self._addrs.primary
                            ? self._addrs.primary.reversed
                            : self._addrs.primary.reversed ^
                                self._addrs.consist.reversed};
      self.direction(addr, reversed ? !dir : dir);
    }
    self.speed(addr, speed);
  }

  /// Count own equal packets
  void countOwnEqualPackets() {
    if (_packets.last == _deques.packet.front()) ++_counts.equal_packets;
    else {
      _counts.equal_packets = 1uz;
      _packets.last = _deques.packet.front();
    }
  }

  /// Reset
  void reset() {
    _counts.bit = _byte = _checksum = 0u;
    _state = Preamble;
  }

  /// Enter or exit service mode
  ///
  /// \param  enter Enter service mode
  void serviceMode(this Decoder auto&& self, bool enter) {
    // Disable other peripherals which might interfere
    if (enter) {
      self.serviceModeHook(true);
      self._mode = Service;
    } else {
      self.serviceModeHook(false);
      self._mode = Operations;
    }
  }

  /// Add app:pom datagrams
  ///
  /// \param  bytes CV values
  void pom(std::unsigned_integral auto... bytes)
    requires(sizeof...(bytes) >= 1uz && sizeof...(bytes) <= 2uz)
  {
    if (!_ch2_data_enabled || !_dcca_window_elapsed) return;
    _deques.pom.clear();
    (_deques.pom.push_back(
       bidi::make_app_pom_datagram(static_cast<uint8_t>(bytes))),
     ...);
  }

  /// Add app:xpom datagrams
  ///
  /// \param  ss    Sequence number
  /// \param  bytes CV values
  void xpom(uint8_t ss, std::span<uint8_t const, 4uz> bytes) {
    if (!_ch2_data_enabled || !_dcca_window_elapsed ||
        std::ranges::any_of(_deques.xpom, [ss](auto const& dg) {
          return ((bidi::detail::decode_lut[dg[0uz]] >> 2u) & 0b11u) == ss;
        }))
      return;
    _deques.xpom.push_back(bidi::make_app_xpom_datagram(ss, bytes));
  }

  /// Add app:search datagrams
  void trackSearch() {
    using std::literals::chrono_literals::operator""s;
    if (!empty(_deques.search) || _backoffs.search) return;
    auto const now{std::chrono::system_clock::now()};
    if (std::chrono::duration_cast<std::chrono::seconds>(now - _tps.init) >=
        30s)
      return;
    if (_tps.search == decltype(_tps.search){}) _tps.search = now;
    // Active address is logon
    if (auto const s{
          static_cast<uint8_t>(std::chrono::duration_cast<std::chrono::seconds>(
                                 _tps.search - _tps.init)
                                 .count())};
        _logon_state == Assigned)
      _deques.search.push_back(
        bidi::make_app_search_datagram(_addrs.logon, 0u, s));
    // Active address is primary
    else if (!_addrs.consist)
      _deques.search.push_back(
        bidi::make_app_search_datagram(_addrs.primary, 0u, s));
    // Active address is consist
    else
      _deques.search.push_back(bidi::make_app_search_datagram(
        _addrs.consist,
        static_cast<uint8_t>((_addrs.consist.reversed ? 0x80u : 0u) |
                             (_addrs.consist & 0x7Fu)),
        s));
  }

  /// Add app:adr_high or app:adr_low datagrams
  void adr() {
    if (!empty(_deques.adr) || !_ch1_addr_enabled || !_dcca_window_elapsed)
      return;
    // Active address is logon
    else if (_logon_state == Assigned) {
      _deques.adr.push_back(bidi::make_app_adr_high_datagram(_addrs.logon));
      _deques.adr.push_back(bidi::make_app_adr_low_datagram(_addrs.logon));
    }
    // Active address...
    else if (_logon_state == Disabled) {
      // ... primary
      if (!_addrs.consist) {
        _deques.adr.push_back(bidi::make_app_adr_high_datagram(_addrs.primary));
        _deques.adr.push_back(bidi::make_app_adr_low_datagram(_addrs.primary));
      }
      // ... or consist
      else {
        auto const cv19{static_cast<uint8_t>(
          (_addrs.consist.reversed ? 0x80u : 0u) | (_addrs.consist & 0x7Fu))};
        _deques.adr.push_back(
          bidi::make_app_adr_high_datagram(_addrs.consist, cv19));
        _deques.adr.push_back(
          bidi::make_app_adr_low_datagram(_addrs.consist, cv19));
      }
    }
  }

  /// Add app:dyn dynamic variable
  ///
  /// \param  d     Dynamic variable data
  /// \param  x     Subindex
  /// \retval true  Dynamic variable added to deque
  /// \retval false Dynamic variable not added to deque
  bool dyn(uint8_t d, uint8_t x) {
    if (full(_deques.dyn) || !_ch2_data_enabled || !_dcca_window_elapsed)
      return false;
    _deques.dyn.push_back(bidi::make_app_dyn_datagram(d, x));
    return true;
  }

  /// Handle app:adr_low and app:adr_high datagrams
  void appAdr(this Decoder auto&& self) {
    if (empty(self._deques.adr)) return;
    self._ch1 = self._deques.adr.front();
    self.transmitBiDi({cbegin(self._ch1), size(self._ch1)});
    self._deques.adr.pop_front();
  }

  /// Handle app:pom
  void appPom(this Decoder auto&& self) {
    if (empty(self._deques.pom)) return;
    auto first{begin(self._ch2)};
    auto const last{cend(self._ch2)};
    do {
      auto const& dg{self._deques.pom.front()};
      first = std::copy_n(cbegin(dg), size(dg), first);
      self._deques.pom.pop_front();
    } while (!empty(self._deques.pom) &&
             last - first >= ssize(self._deques.pom.front()));
    self.transmitBiDi({cbegin(self._ch2), first});
  }

  /// Handle app:dyn
  void appDyn(this Decoder auto&& self) {
    if (empty(self._deques.dyn)) return;
    auto first{begin(self._ch2)};
    auto const last{cend(self._ch2)};
    do {
      auto const& dg{self._deques.dyn.front()};
      first = std::copy_n(cbegin(dg), size(dg), first);
      self._deques.dyn.pop_front();
    } while (!empty(self._deques.dyn) &&
             last - first >= ssize(self._deques.dyn.front()));
    self.transmitBiDi({cbegin(self._ch2), first});
  }

  /// Handle app:xpom
  void appXpom(this Decoder auto&& self) {
    if (empty(self._deques.xpom)) return;
    auto const& dg{self._deques.xpom.front()};
    std::copy(cbegin(dg), cend(dg), begin(self._ch2));
    self.transmitBiDi({cbegin(self._ch2), size(dg)});
    self._deques.xpom.pop_front();
  }

  /// Handle app:search
  void appSearch(this Decoder auto&& self) {
    if (empty(self._deques.search)) return;
    auto const& dg{self._deques.search.front()};
    std::ranges::copy(dg, begin(self._ch2));
    self.transmitBiDi({cbegin(self._ch2), size(dg)});
    self._deques.search.pop_front();
  }

  /// Handle app:logon
  void appLogon(this Decoder auto&& self, uint32_t ch) {
    if (empty(self._deques.logon)) return;
    if (auto const& dg{self._deques.logon.front()}; ch == 1u) {
      std::copy(begin(dg), begin(dg) + 2, begin(self._ch1));
      self.transmitBiDi({cbegin(self._ch1), size(self._ch1)});
    } else {
      std::copy(begin(dg) + 2, end(dg), begin(self._ch2));
      self.transmitBiDi({cbegin(self._ch2), size(self._ch2)});
      self._deques.logon.pop_front();
    }
  }

  /// Handle acknowledge
  ///
  /// This will implicitly get called if no other datagrams are queued for
  /// channel 2.
  void ack(this Decoder auto&& self) {
    if (!self._ch2_data_enabled || !self._dcca_window_elapsed) return;
    self.transmitBiDi({&bidi::acks[0uz].value(), sizeof(bidi::Ack)});
  }

  /// Logon store
  ///
  /// RCN-218 requires us to answer extended packets directly in the following
  /// cutout. This is so time-critical that logon information can only be stored
  /// asynchronously...
  void logonStore(this Decoder auto&& self) {
    if (!(self._logon_state == Assigned)) return;

    // Encode logon address
    std::array<uint8_t, 2uz> logon_addr_cvs{};
    encode_address(self._addrs.logon, begin(logon_addr_cvs));

    // Logon assign is permanent
    if (self._addrs.primary == self._addrs.logon) {
      if (self._addrs.logon.type == Address::BasicLoco) {
        self.writeCv(1u - 1u, logon_addr_cvs[0uz]);
        self.writeCv(29u - 1u, false, 5u);
      } else {
        self.writeCv(17u - 1u, logon_addr_cvs[0uz]);
        self.writeCv(18u - 1u, logon_addr_cvs[1uz]);
        self.writeCv(29u - 1u, true, 5u);
      }
    }

    // Every assign clears eventually set consist address
    self.writeCv(19u - 1u, 0u);
    self.writeCv(20u - 1u, 0u);

    self._ids.cs.front() = self._ids.cs.back();
    self.writeCv(DCC_RX_LOGON_CID_CV_ADDRESS + 0u,
                 static_cast<uint8_t>(self._ids.cs.back() >> 8u));
    self.writeCv(DCC_RX_LOGON_CID_CV_ADDRESS + 1u,
                 static_cast<uint8_t>(self._ids.cs.back()));

    self._ids.session.front() = self._ids.session.back();
    self.writeCv(DCC_RX_LOGON_SID_CV_ADDRESS, self._ids.session.back());
    self.writeCv(DCC_RX_LOGON_ADDRESS_CV_ADDRESS + 0u, logon_addr_cvs[0uz]);
    self.writeCv(DCC_RX_LOGON_ADDRESS_CV_ADDRESS + 1u, logon_addr_cvs[1uz]);
  }

  /// Update quality of service every 200 packets (roughly every 2 seconds)
  void updateQos() {
    if (_counts.preamble < 200uz) return;
    _qos = static_cast<uint8_t>(
      100uz - (std::min(_counts.packet + 1uz, _counts.preamble) * 100uz) /
                _counts.preamble);
    _counts.packet = _counts.preamble = 0uz;
  }

  /// Update time points
  void updateTimePoints() {
    using std::literals::chrono_literals::operator""s;
    auto const now{std::chrono::system_clock::now()};

    // DCC-A window elapses 1s after initialization. Since LOGON_ENABLE must be
    // sent every 300 ms, this should be sufficient.
    if (!_dcca_window_elapsed) _dcca_window_elapsed = now - _tps.init >= 1s;

    // Allow track search again if time between two packets is >=1s
    if (now - _tps.packet >= 1s) {
      _backoffs.search.now();
      _tps.search = decltype(_tps.search){};
      _tps.init = now;
    }

    _tps.packet = now;
  }

  /// (Re)initialize after POM write
  ///
  /// \param  cv_addr CV address
  void pomInit(this Decoder auto&& self, uint32_t cv_addr) {
    if (std::ranges::contains(_init_cv_addrs, cv_addr)) {
      if (cv_addr == 1u - 1u) self.writeCv(29u - 1u, false, 5u);
      self.init();
    }
  }

  /// (Re)initialize after XPOM write
  ///
  /// \param  cv_addr CV address
  void xpomInit(this Decoder auto&& self, uint32_t cv_addr) {
    if (std::ranges::any_of(_init_cv_addrs, [cv_addr](auto v) {
          return v >= cv_addr && v <= cv_addr + 3u;
        })) {
      if (cv_addr == 1u - 1u) self.writeCv(29u - 1u, false, 5u);
      self.init();
    }
  }

  // CVs where modification requires call of `init()`
  static constexpr std::array<uint8_t, 9uz> _init_cv_addrs{1u - 1u,
                                                           15u - 1u,
                                                           16u - 1u,
                                                           17u - 1u,
                                                           18u - 1u,
                                                           19u - 1u,
                                                           20u - 1u,
                                                           28u - 1u,
                                                           29u - 1u};

  // Counts
  struct {
    size_t one_bit{};        ///< Consecutive ones
    size_t bit{};            ///< Current bits
    size_t packet{};         ///< Successfully received packets
    size_t preamble{};       ///< Successfully received preambles
    size_t equal_packets{};  ///< Equal packets
    size_t decoder_unique{}; ///< app:decoder_unique transmissions
  } _counts{};

  // Time points
  struct {
    std::chrono::time_point<std::chrono::system_clock> init{};
    std::chrono::time_point<std::chrono::system_clock> packet{};
    std::chrono::time_point<std::chrono::system_clock> search{};
  } _tps{};

  // Deques
  struct {
    ztl::inplace_deque<Packet, DCC_RX_DEQUE_SIZE> packet{};
    ztl::inplace_deque<
      bidi::Datagram<bidi::datagram_size<bidi::Bits::_48>>,
      (256uz + ((256uz + 31uz - 1uz) / 31uz) * 2uz + 6uz - 1uz) / 6uz>
      logon{}; // https://github.com/ZIMO-Elektronik/DCC/issues/18
    ztl::inplace_deque<bidi::Datagram<bidi::datagram_size<bidi::Bits::_18>>,
                       DCC_RX_BIDI_APP_DYN_DEQUE_SIZE>
      dyn{};
    ztl::inplace_deque<bidi::Datagram<bidi::datagram_size<bidi::Bits::_36>>,
                       1uz>
      search{};
    ztl::inplace_deque<bidi::Datagram<bidi::datagram_size<bidi::Bits::_12>>,
                       2uz>
      adr{};
    ztl::inplace_deque<bidi::Datagram<bidi::datagram_size<bidi::Bits::_12>>,
                       2uz>
      pom{};
    ztl::inplace_deque<bidi::Datagram<bidi::datagram_size<bidi::Bits::_36>>,
                       4uz>
      xpom{};
  } _deques{};

  // Packets
  struct {
    Packet current{}; ///< Current packet
    Packet last{};    ///< Last executed packet
    Packet pom{};     ///< Last executed POM packet
  } _packets{};

  // Datagrams
  struct {
    bidi::Datagram<bidi::datagram_size<bidi::Bits::_48>> short_info{};
    bidi::Datagram<bidi::datagram_size<bidi::Bits::_48>> decoder_state{};
  } _datagrams{};

  // Backoffs
  struct {
    Backoff logon{};
    Backoff search{};
  } _backoffs{};

  // IDs
  struct {
    std::array<uint8_t, 4uz> decoder{}; ///< Decoder ID
    std::array<uint16_t, 2uz> cs{};     ///< Command station ID
    std::array<uint8_t, 2uz> session{}; ///< Session ID
  } _ids{};

  Addresses _addrs{};     ///< Addresses
  Instruction _instr{};   ///< Current instruction
  uint8_t _byte{};        ///< Current byte
  uint8_t _checksum{};    ///< On-the-fly calculated checksum
  uint8_t _index_reg{1u}; ///< Paged mode index register

  // Buffers
  bidi::Channel1 _ch1{};
  bidi::Channel2 _ch2{};

  uint8_t _qos{}; ///< Quality of service

  enum : uint8_t { Operations, Service } _mode{};
  enum : uint8_t { Preamble, Startbit, Data, Endbit } _state{};
  enum : uint8_t { Disabled, Enabled, Selected, Assigned } _logon_state{};

  // Not bitfields as those are most likely mutated in interrupt context
  bool _is_halfbit{};
  bool _packet_end{};
  bool _ch1_addr_enabled{};
  bool _ch2_data_enabled{};
  bool _ch2_consist_enabled{};
  bool _dcca_enabled{};
  bool _dcca_window_elapsed{};

  bool _enabled : 1 {};
  bool _cvs_locked : 1 {};
  bool _f0_exception : 1 {};
  bool _man : 1 {};
};

} // namespace dcc::rx
