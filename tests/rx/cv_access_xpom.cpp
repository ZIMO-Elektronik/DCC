#include "../utility.hpp"
#include "rx_test.hpp"

TEST_F(RxTest, cv_access_xpom_verify_bytes) {
  auto ss{random_interval<uint8_t>(0u, 3u)};
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto packet{make_cv_access_xpom_verify_packet(_addrs.primary, ss, cv_addr)};

  EXPECT_CALL(
    _mock,
    readCvs(cv_addr, A<std::function<void(std::array<uint8_t, 4uz>)>>()));
  ReceiveAndExecute(packet);
}

TEST_F(RxTest, cv_access_xpom_write_bytes) {
  {
    uint8_t ss{0b00u};
    auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
    auto cv0{random_interval<uint8_t>(0u, 255u)};
    auto packet{
      make_cv_access_xpom_write_packet(_addrs.primary, ss, cv_addr, cv0)};

    std::array cv_values{cv0};
    EXPECT_CALL(_mock,
                writeCvs(cv_addr,
                         SpanEq(cv_values),
                         A<std::function<void(std::array<uint8_t, 4uz>)>>()));
    ReceiveAndExecuteTwice(packet);
  }

  {
    uint8_t ss{0b01u};
    auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
    auto cv0{random_interval<uint8_t>(0u, 255u)};
    auto cv1{random_interval<uint8_t>(0u, 255u)};
    auto packet{
      make_cv_access_xpom_write_packet(_addrs.primary, ss, cv_addr, cv0, cv1)};

    std::array cv_values{cv0, cv1};
    EXPECT_CALL(_mock,
                writeCvs(cv_addr,
                         SpanEq(cv_values),
                         A<std::function<void(std::array<uint8_t, 4uz>)>>()));
    ReceiveAndExecuteTwice(packet);
  }

  {
    uint8_t ss{0b10u};
    auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
    auto cv0{random_interval<uint8_t>(0u, 255u)};
    auto cv1{random_interval<uint8_t>(0u, 255u)};
    auto cv2{random_interval<uint8_t>(0u, 255u)};
    auto packet{make_cv_access_xpom_write_packet(
      _addrs.primary, ss, cv_addr, cv0, cv1, cv2)};

    std::array cv_values{cv0, cv1, cv2};
    EXPECT_CALL(_mock,
                writeCvs(cv_addr,
                         SpanEq(cv_values),
                         A<std::function<void(std::array<uint8_t, 4uz>)>>()));
    ReceiveAndExecuteTwice(packet);
  }

  {
    uint8_t ss{0b11u};
    auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
    auto cv0{random_interval<uint8_t>(0u, 255u)};
    auto cv1{random_interval<uint8_t>(0u, 255u)};
    auto cv2{random_interval<uint8_t>(0u, 255u)};
    auto cv3{random_interval<uint8_t>(0u, 255u)};
    auto packet{make_cv_access_xpom_write_packet(
      _addrs.primary, ss, cv_addr, cv0, cv1, cv2, cv3)};

    std::array cv_values{cv0, cv1, cv2, cv3};
    EXPECT_CALL(_mock,
                writeCvs(cv_addr,
                         SpanEq(cv_values),
                         A<std::function<void(std::array<uint8_t, 4uz>)>>()));
    ReceiveAndExecuteTwice(packet);
  }
}

TEST_F(RxTest, cv_access_xpom_write_bit) {
  auto ss{random_interval<uint8_t>(0u, 3u)};
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto bit{static_cast<bool>(random_interval(0u, 1u))};
  auto pos{random_interval(0u, 7u)};
  auto packet{
    make_cv_access_xpom_write_packet(_addrs.primary, ss, cv_addr, bit, pos)};

  EXPECT_CALL(_mock, writeCv(cv_addr, bit, pos));
  EXPECT_CALL(
    _mock,
    readCvs(cv_addr, A<std::function<void(std::array<uint8_t, 4uz>)>>()));
  ReceiveAndExecuteTwice(packet);
}

// https://github.com/ZIMO-Elektronik/DCC/issues/214
TEST_F(
  RxTest,
  cv_access_xpom_write_byte_operations_mode_init_does_not_read_cvs_before_async_write_finishes) {
  auto ss{random_interval<uint8_t>(0u, 3u)};
  auto cv_addr{1u - 1u};
  auto cv0{7u};
  auto packet{
    make_cv_access_xpom_write_packet(_addrs.primary, ss, cv_addr, cv0)};

  std::array cv_values{cv0};
  EXPECT_CALL(_mock,
              writeCvs(cv_addr,
                       SpanEq(cv_values),
                       A<std::function<void(std::array<uint8_t, 4uz>)>>()));
  EXPECT_CALL(_mock, readCv(_)).Times(0);
  ReceiveAndExecuteTwice(packet);
}

// https://github.com/ZIMO-Elektronik/DCC/issues/214
//
// XPOM bit writes are PITA. Since there is no XPOM write bit overload (because
// fuck no), each bit write is split into a normal POM bit write and an XPOM
// verify. The bit write is synchronous because otherwise we'd have to put the
// XPOM verify inside the callback and this gets nasty fast.
TEST_F(RxTest,
       cv_access_xpom_write_bit_operations_mode_is_always_synchronously) {
  auto ss{random_interval<uint8_t>(0u, 3u)};
  auto cv_addr{28u - 1u};
  auto bit{static_cast<bool>(random_interval(0u, 1u))};
  auto pos{random_interval(0u, 7u)};
  auto packet{
    make_cv_access_xpom_write_packet(_addrs.primary, ss, cv_addr, bit, pos)};

  EXPECT_CALL(_mock, writeCv(cv_addr, bit, pos)).WillOnce(Return(bit));
  EXPECT_CALL(_mock, readCv(_)).BASIC_ADDRESS_READ_CV_INIT_SEQUENCE();
  EXPECT_CALL(
    _mock,
    readCvs(cv_addr, A<std::function<void(std::array<uint8_t, 4uz>)>>()));
  ReceiveAndExecuteTwice(packet);
}
