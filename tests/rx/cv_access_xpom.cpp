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

  InSequence s;
  EXPECT_CALL(_mock, writeCv(cv_addr + 0u, bit, pos));
  EXPECT_CALL(
    _mock,
    readCvs(cv_addr, A<std::function<void(std::array<uint8_t, 4uz>)>>()));
  ReceiveAndExecuteTwice(packet);
}
