
#include "../utility.hpp"
#include "rx_test.hpp"

using namespace dcc::bidi;

TEST_F(RxTest, app_xpom) {
  auto ss{random_interval<uint8_t>(0u, 3u)};
  auto cv_addr{random_interval(30u, smath::pow(2u, 10u) - 1u)};
  auto packet{make_cv_access_xpom_verify_packet(_addrs.primary, ss, cv_addr)};

  std::array<uint8_t, 4uz> cv_values{0u, 1u, 2u, 3u};
  EXPECT_CALL(
    _mock, readCvs(cv_addr, A<std::function<void(std::array<uint8_t, 4uz>)>>()))
    .WillOnce(InvokeArgument<1uz>(cv_values));
  Receive(packet)->LeaveCutout()->Execute()->EnterCutout();

  auto datagram{make_app_xpom_datagram(ss, cv_values)};
  EXPECT_CALL(_mock, transmitBiDi(DatagramEq(datagram))).Times(1);
  BiDiChannel2();
}

// https://github.com/ZIMO-Elektronik/DCC/issues/170
TEST_F(RxTest, app_xpom_has_higher_priority_than_app_pom) {
  auto ss{random_interval<uint8_t>(0u, 3u)};
  auto cv_addr{random_interval(0u, smath::pow(2u, 10u) - 1u)};
  auto pom_packet{make_cv_access_long_verify_packet(_addrs.primary, cv_addr)};
  auto xpom_packet{
    make_cv_access_xpom_verify_packet(_addrs.primary, ss, cv_addr)};

  // Leave a ID0 app:pom datagram in the queue
  std::array<uint8_t, 4uz> cv_values{0u, 1u, 2u, 3u};
  EXPECT_CALL(_mock, readCv(cv_addr, _, A<std::function<void(uint8_t)>>()))
    .WillOnce(InvokeArgument<2uz>(cv_values[0uz]));
  ReceiveAndExecute(pom_packet);

  EXPECT_CALL(
    _mock, readCvs(cv_addr, A<std::function<void(std::array<uint8_t, 4uz>)>>()))
    .WillOnce(InvokeArgument<1uz>(cv_values));
  Receive(xpom_packet)->LeaveCutout()->Execute()->Receive(xpom_packet);

  auto datagram{make_app_xpom_datagram(ss, cv_values)};
  EXPECT_CALL(_mock, transmitBiDi(DatagramEq(datagram))).Times(1);
  BiDiChannel2();
}
