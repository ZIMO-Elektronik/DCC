#include "../utility.hpp"
#include "rx_test.hpp"

TEST_F(RxTest, cv_access_long_verify_bit_service_mode) {
  EnterServiceMode();

  // Don't write any CV which might trigger config (e.g. 1, 28, ...)!
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto bit{static_cast<bool>(random_interval(0u, 1u))};
  auto pos{random_interval(0u, 7u)};
  auto packet{
    dcc::make_cv_access_long_verify_service_packet(cv_addr, bit, pos)};

  // 5 or more identical packets
  EXPECT_CALL(_mock, readCv(cv_addr, bit, pos)).WillOnce(Return(bit));
  EXPECT_CALL(_mock, serviceAck());
  for (auto i{0uz}; i < 5uz; ++i) ReceiveAndExecute(packet);
}

TEST_F(RxTest, cv_access_long_verify_bit_operations_mode) {
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto bit{static_cast<bool>(random_interval(0u, 1u))};
  auto pos{random_interval(0u, 7u)};
  auto packet{
    dcc::make_cv_access_long_verify_packet(_addrs.primary, cv_addr, bit, pos)};

  EXPECT_CALL(_mock, readCv(cv_addr, bit, pos)).WillOnce(Return(bit));
  ReceiveAndExecute(packet);
}

TEST_F(RxTest, cv_access_long_verify_byte_operations_mode) {
  auto cv_addr{random_interval(0u, smath::pow(2u, 10u) - 1u)};
  auto packet{make_cv_access_long_verify_packet(_addrs.primary, cv_addr)};

  EXPECT_CALL(_mock, readCv(cv_addr, _, A<std::function<void(uint8_t)>>()))
    .WillOnce(InvokeArgument<2uz>(random_interval<uint8_t>(0u, 255u)));
  ReceiveAndExecute(packet);
}

TEST_F(RxTest, cv_access_long_verify_byte_service_mode) {
  EnterServiceMode();

  auto cv_addr{random_interval(0u, smath::pow(2u, 10u) - 1u)};
  auto packet{dcc::make_cv_access_long_verify_service_packet(cv_addr, 42u)};

  // 5 or more identical packets
  EXPECT_CALL(_mock, readCv(cv_addr, 42u)).WillOnce(Return(42u));
  EXPECT_CALL(_mock, serviceAck());
  for (auto i{0uz}; i < 5uz; ++i) ReceiveAndExecute(packet);
}

TEST_F(RxTest, cv_access_long_write_bit_service_mode) {
  EnterServiceMode();

  // Don't write any CV which might trigger config (e.g. 1, 28, ...)!
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto bit{static_cast<bool>(random_interval(0u, 1u))};
  auto pos{random_interval(0u, 7u)};
  auto packet{dcc::make_cv_access_long_write_service_packet(cv_addr, bit, pos)};

  // 5 or more identical packets
  EXPECT_CALL(_mock, writeCv(cv_addr, bit, pos)).WillOnce(Return(bit));
  EXPECT_CALL(_mock, serviceAck());
  for (auto i{0uz}; i < 5uz; ++i) ReceiveAndExecute(packet);
}

TEST_F(RxTest, cv_access_long_write_bit_operations_mode) {
  // Don't write any CV which might trigger config (e.g. 1, 28, ...)!
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto bit{static_cast<bool>(random_interval(0u, 1u))};
  auto pos{random_interval(0u, 7u)};
  auto packet{
    make_cv_access_long_write_packet(_addrs.primary, cv_addr, bit, pos)};

  // 2 or more identical packets
  EXPECT_CALL(_mock, writeCv(cv_addr, bit, pos, A<std::function<void(bool)>>()))
    .WillOnce(InvokeArgument<3uz>(bit));
  ReceiveAndExecuteTwice(packet);
}

TEST_F(RxTest, cv_access_long_write_byte_operations_mode) {
  // Don't write any CV which might trigger config (e.g. 1, 28, ...)!
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto byte{random_interval<uint8_t>(0u, 255u)};

  EXPECT_CALL(_mock, writeCv(cv_addr, byte, A<std::function<void(uint8_t)>>()))
    .WillOnce(InvokeArgument<2uz>(byte));
  ReceiveAndExecuteTwice(
    make_cv_access_long_write_packet(_addrs.primary, cv_addr, byte));
}

TEST_F(
  RxTest,
  cv_access_long_write_byte_operations_mode_requires_two_identical_not_back_to_back_packets) {
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto byte{random_interval<uint8_t>(0u, 255u)};
  auto packet{make_cv_access_long_write_packet(_addrs.primary, cv_addr, byte)};

  EXPECT_CALL(_mock, writeCv(cv_addr, byte, A<std::function<void(uint8_t)>>()))
    .WillOnce(InvokeArgument<2uz>(byte));

  ReceiveAndExecute(packet);

  auto other_packet_to_different_address{dcc::make_f0_f4_packet(42u, 0b1u)};
  ReceiveAndExecute(other_packet_to_different_address);

  ReceiveAndExecute(packet);
}

TEST_F(
  RxTest,
  cv_access_long_write_byte_operations_mode_interrupted_by_packet_to_same_address) {
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto byte{random_interval<uint8_t>(0u, 255u)};
  auto packet{make_cv_access_long_write_packet(_addrs.primary, cv_addr, byte)};

  EXPECT_CALL(_mock, writeCv(cv_addr, byte, A<std::function<void(uint8_t)>>()))
    .Times(0);

  ReceiveAndExecute(packet);

  auto other_packet_to_same_address{make_f0_f4_packet(_addrs.primary, 0b1u)};
  ReceiveAndExecute(other_packet_to_same_address);

  ReceiveAndExecute(packet);
}

TEST_F(RxTest, cv_access_long_write_byte_service_mode) {
  EnterServiceMode();

  // Don't write any CV which might trigger config (e.g. 1, 28, ...)!
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto byte{random_interval<uint8_t>(0u, 255u)};
  auto packet{dcc::make_cv_access_long_write_service_packet(cv_addr, byte)};

  // 5 or more identical packets
  EXPECT_CALL(_mock, writeCv(cv_addr, byte));
  for (auto i{0uz}; i < 5uz; ++i) ReceiveAndExecute(packet);
}

// https://github.com/ZIMO-Elektronik/DCC/issues/214
TEST_F(
  RxTest,
  cv_access_long_write_bit_operations_mode_init_does_not_read_cvs_before_async_write_finishes) {
  auto cv_addr{1u - 1u};
  auto bit{static_cast<bool>(random_interval(0u, 1u))};
  auto pos{random_interval(0u, 6u)};
  auto packet{
    make_cv_access_long_write_packet(_addrs.primary, cv_addr, bit, pos)};

  // 2 or more identical packets
  EXPECT_CALL(_mock,
              writeCv(cv_addr, bit, pos, A<std::function<void(bool)>>()));
  EXPECT_CALL(_mock, readCv(_)).Times(0);
  ReceiveAndExecuteTwice(packet);
}

// https://github.com/ZIMO-Elektronik/DCC/issues/214
TEST_F(
  RxTest,
  cv_access_long_write_byte_operations_mode_init_does_not_read_cvs_before_async_write_finishes) {
  auto cv_addr{1u - 1u};
  auto byte{random_interval<uint8_t>(1u, 127u)};
  auto packet{make_cv_access_long_write_packet(_addrs.primary, cv_addr, byte)};

  // 2 or more identical packets
  EXPECT_CALL(_mock, writeCv(cv_addr, byte, A<std::function<void(uint8_t)>>()));
  EXPECT_CALL(_mock, readCv(_)).Times(0);
  ReceiveAndExecuteTwice(packet);
}
