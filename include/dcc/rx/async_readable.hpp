// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/// Asynchronously readable
///
/// \file   dcc/rx/async_readable.hpp
/// \author Vincent Hamp
/// \date   29/11/2022

#pragma once

#include <array>
#include <concepts>
#include <cstdint>

namespace dcc::rx {

template<typename T>
concept AsyncReadable = requires(T t, uint32_t cv_addr, uint8_t byte) {
  {
    t.readCv(cv_addr, byte, [](uint8_t) {})
  } -> std::same_as<void>;
  {
    t.readCvs(cv_addr, [](std::array<uint8_t, 4uz>) {})
  } -> std::same_as<void>;
};

} // namespace dcc::rx
