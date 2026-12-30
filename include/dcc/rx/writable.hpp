// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// Writable
///
/// \file   dcc/rx/writable.hpp
/// \author Vincent Hamp
/// \date   29/11/2022

#pragma once

#include <array>
#include <concepts>
#include <cstdint>
#include <span>

namespace dcc::rx {

template<typename T>
concept Writable = requires(T t,
                            uint32_t cv_addr,
                            bool bit,
                            uint32_t pos,
                            uint8_t byte,
                            std::span<uint8_t const> bytes) {
  { t.writeCv(cv_addr, bit, pos) } -> std::convertible_to<bool>;
  { t.writeCv(cv_addr, byte) } -> std::convertible_to<uint8_t>;
  {
    t.writeCvs(cv_addr, bytes)
  } -> std::convertible_to<std::array<uint8_t, 4uz>>;
};

} // namespace dcc::rx
