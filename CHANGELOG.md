# Changelog

## 0.52.0
- Add CV read/write overloads for XPOM ([#212](https://github.com/ZIMO-Elektronik/DCC/issues/212))
  ```cpp
  std::array<uint8_t, 4uz> readCvs(uint32_t cv_addr)
  std::array<uint8_t, 4uz> writeCvs(uint32_t cv_addr, std::span<uint8_t const> bytes)
  void readCvs(uint32_t cv_addr, std::function<void(std::array<uint8_t, 4uz>)> cb);
  void writeCvs(uint32_t cv_addr, std::span<uint8_t const> bytes, std::function<void(std::array<uint8_t, 4uz>)> cb);
  ```
- Bugfix `init()` after CV access write doesn't read CVs before async write has finished ([#214](https://github.com/ZIMO-Elektronik/DCC/issues/214))
- Bugfix prevent multiple XPOM datagrams with identical sequence number ([#215](https://github.com/ZIMO-Elektronik/DCC/issues/215))

## 0.51.4
- Update to ZTL 0.26.1

## 0.51.3
- Bugfix ignore reserved assign modes ([#209](https://github.com/ZIMO-Elektronik/DCC/issues/209))

## 0.51.2
- Bugfix ignore extended loco address 0 ([#129](https://github.com/ZIMO-Elektronik/DCC/issues/129))
- Bugfix encoding of `app:adr_high` and `app:adr_low` does not depend the value of the address ([#204](https://github.com/ZIMO-Elektronik/DCC/issues/204))
- Bugfix reject reserved assign modes ([#206](https://github.com/ZIMO-Elektronik/DCC/issues/206))

## 0.51.1
- Bugfix transmit implicit ACK if there are no datagrams for channel 2 ([#45](https://github.com/ZIMO-Elektronik/DCC/issues/45))
- Bugfix `GET_DATA_*` datagrams always contain CRC ([#200](https://github.com/ZIMO-Elektronik/DCC/issues/200))

## 0.51.0
- Add binary state support ([#81](https://github.com/ZIMO-Elektronik/DCC/issues/81))
- Add analog function support ([#196](https://github.com/ZIMO-Elektronik/DCC/issues/196))
- Refactor `app:dyn` deque design ([#195](https://github.com/ZIMO-Elektronik/DCC/issues/195))

## 0.50.2
- More fine-grained concepts for transmitter (e.g. `BiDi` or `TrackOutputs`) ([#177](https://github.com/ZIMO-Elektronik/DCC/issues/177))
- Bugfix don't forward logon as primary address ([#124](https://github.com/ZIMO-Elektronik/DCC/issues/124))

## 0.50.1
- Bugfix ESP-IDF for Linux requires `driver` component

## 0.50.0
- Add [RCN-218](https://normen.railcommunity.de/RCN-218.pdf) `GET_DATA_*` support ([#18](https://github.com/ZIMO-Elektronik/DCC/issues/18))
- Add POM ID0 datagrams from [RCN-217](https://normen.railcommunity.de/RCN-217.pdf) 4.3.2 ([#20](https://github.com/ZIMO-Elektronik/DCC/issues/20))
- Revert CV access packets are answered with 2x ACKs as long as busy ([#114](https://github.com/ZIMO-Elektronik/DCC/issues/114))
- Bugfix CV bit write in operations mode answered with POM ID0 datagram ([#172](https://github.com/ZIMO-Elektronik/DCC/issues/172))
- Bugfix `DCCypher` swaps 0 and 1 in the command station feature identification packet ([#182](https://github.com/ZIMO-Elektronik/DCC/issues/182))
- Remove `DCC_RX_LOGON_DID_CV_ADDRESS` in favor of manufacturer unique number (MUN) from [BiDi CV page](https://normen.railcommunity.de/RCN-217.pdf)
- Remove `bidi::Dissector(Datagram<> encoded, Address addr)` constructor, as the address is no longer sufficient to uniquely identify an RCN-218 datagram ([#188](https://github.com/ZIMO-Elektronik/DCC/issues/188))
- Remove `Errorable` concept

## 0.49.0
- Use manufacturer unique number (MUN) from [BiDi CV page]((https://normen.railcommunity.de/RCN-217.pdf)) as [RCN-218](https://normen.railcommunity.de/RCN-218.pdf) DID ([#56](https://github.com/ZIMO-Elektronik/DCC/issues/56))
- Switch from [CRTP](https://en.wikipedia.org/wiki/Curiously_recurring_template_pattern) to [deducing **this**](https://cppreference.com/cpp/language/function#Explicit_object_parameter) ([#56](https://github.com/ZIMO-Elektronik/DCC/issues/56))
- Rename `rx::CrtpBase` to `rx::Base`
- Rename `tx::CrtpBase` to `tx::Base`
- Add `tx::PacketsBase` and `tx::TimingsBase` aliases

## 0.48.3
- Bugfix `DCCypher` example CV access bit manipulation description bit inverted ([#173](https://github.com/ZIMO-Elektronik/DCC/issues/173))

## 0.48.2
- Bugfix pending `app:pom` blocks `app:xpom` ([#170](https://github.com/ZIMO-Elektronik/DCC/issues/170))

## 0.48.1
- Bugfix RMT encoder ([#168](https://github.com/ZIMO-Elektronik/DCC/issues/168))

## 0.48.0
- Add XPOM support ([#122](https://github.com/ZIMO-Elektronik/DCC/issues/122))
- [RCN-218](https://normen.railcommunity.de/RCN-218.pdf) compliance ([#161](https://github.com/ZIMO-Elektronik/DCC/issues/161))
  - 4th transmission of `app:decoder_unique` invokes `error()`
  - Unsupported SELECT queries are answered with 8x NAK
- More fine-grained concepts for receiver (e.g. `BiDi` or `Operable`)
- Remove high-current BiDi support (must be implemented by the user)
- Bugfix `bidi::Dissector` invalidates valid channel 2 data ([#163](https://github.com/ZIMO-Elektronik/DCC/issues/163))
- Bugfix `esp_linux_helper.h` is deprecated ([#165](https://github.com/ZIMO-Elektronik/DCC/issues/165))

## 0.47.0
- Short and long multi-function addresses don't compare equal ([#151](https://github.com/ZIMO-Elektronik/DCC/issues/151))
- Clear CV29:5 when writing basic address to CV1 ([#151](https://github.com/ZIMO-Elektronik/DCC/issues/151))
- Remove compatibility with ESP-IDF 5.1.0

## 0.46.5
- `DCC_STANDARD_COMPLIANCE` determines whether short and long multi-function addresses compare equal ([#151](https://github.com/ZIMO-Elektronik/DCC/issues/151))
- Bugfix NMRA truncated packet test ([#157](https://github.com/ZIMO-Elektronik/DCC/issues/157))

## 0.46.4
- Bugfix reset track search after 1s without signal ([#149](https://github.com/ZIMO-Elektronik/DCC/issues/149))

## 0.46.3
- Rename `make_special_operating_modes` to `make_special_operating_modes_packet`
- Bugfix copy/paste error at east-west directions ([#147](https://github.com/ZIMO-Elektronik/DCC/issues/147))

## 0.46.2
- Add getter for address of last transmission to `tx::CrtpBase` ([#140](https://github.com/ZIMO-Elektronik/DCC/issues/140))
- Bugfix `rx::CrtpBase::init()` clears deques ([#141](https://github.com/ZIMO-Elektronik/DCC/issues/141))
- Bugfix CV bit manipulation operations mode ([#142](https://github.com/ZIMO-Elektronik/DCC/issues/142))

## 0.46.1
- Bugfix workaround for old app:info (id3) datagrams in channel 2 ([#138](https://github.com/ZIMO-Elektronik/DCC/issues/138))

## 0.46.0
- Add `DCCypher` web app ([#126](https://github.com/ZIMO-Elektronik/DCC/pull/126))
- Add accessory support to `bidi::Dissector` ([#98](https://github.com/ZIMO-Elektronik/DCC/issues/98))
- Add CV access short form for CV19/20 ([#132](https://github.com/ZIMO-Elektronik/DCC/issues/132))
- Bugfix incorrect calculation of QoS ([#127](https://github.com/ZIMO-Elektronik/DCC/issues/127))
- Bugfix hardened instruction decoding ([#128](https://github.com/ZIMO-Elektronik/DCC/issues/128))
- Bugfix track search does not return consist address ([#133](https://github.com/ZIMO-Elektronik/DCC/issues/133))

## 0.45.0
- Block `rx::CrtpBase::biDiChannel1` and `rx::CrtpBase::biDiChannel2` outside of BiDi cutout ([#110](https://github.com/ZIMO-Elektronik/DCC/issues/110))
- Bugfix [RCN-217](https://normen.railcommunity.de/RCN-217.pdf) explicitly requires that POM ID0 datagrams must follow any packet ([#113](https://github.com/ZIMO-Elektronik/DCC/issues/113))
- Bugfix CV access packets are answered with 2x ACKs as long as busy ([#114](https://github.com/ZIMO-Elektronik/DCC/issues/114))
- Bugfix unknown BiDi ID causes out of bounds access ([#130](https://github.com/ZIMO-Elektronik/DCC/issues/130))

## 0.44.5
- Bugfix `make_logon_assign_packet` ([#102](https://github.com/ZIMO-Elektronik/DCC/issues/102))
- Bugfix POM queue not cleared on new CV access packet ([#105](https://github.com/ZIMO-Elektronik/DCC/issues/105))

## 0.44.4
- Bugfix [RCN-218](https://normen.railcommunity.de/RCN-218.pdf) address encoding for permanent assign during LOGON_ASSIGN ([#100](https://github.com/ZIMO-Elektronik/DCC/issues/100))

## 0.44.3
- Add app:pom for accessory decoders to `bidi::Dissector` ([#98](https://github.com/ZIMO-Elektronik/DCC/issues/98))

## 0.44.2
- Bugfix remove `make_cv_access_long_*` functions which only take `Address::value_type` ([#96](https://github.com/ZIMO-Elektronik/DCC/issues/96))

## 0.44.1
- Bugfix logon must distinguish between cold and warm start ([#94](https://github.com/ZIMO-Elektronik/DCC/issues/94))

## 0.44.0
- Revert remove `DCC_RX_MIN_CV_WRITE_PACKETS` and add `DCC_STANDARD_COMPLIANCE` CMake option
- Add `DCC_RX_LOGON_DID_CV_ADDRESS`, `DCC_RX_LOGON_CID_CV_ADDRESS`, `DCC_RX_LOGON_SID_CV_ADDRESS` and `DCC_RX_LOGON_ADDRESS_CV_ADDRESS` CMake options
- Bugfix logon address de-/encoding ([#91](https://github.com/ZIMO-Elektronik/DCC/issues/91))
- Bugfix standard compliant LOGON_ENABLE ([#93](https://github.com/ZIMO-Elektronik/DCC/issues/93))

## 0.43.0
- Remove `DCC_STANDARD_COMPLIANCE` CMake option
- Add `DCC_RX_MIN_CV_WRITE_PACKETS` CMake option
- Keep track of last CV access packet for app:pom ([#90](https://github.com/ZIMO-Elektronik/DCC/issues/90))

## 0.42.1
- Bugfix wrong EStop decoding ([#86](https://github.com/ZIMO-Elektronik/DCC/issues/86))
- Bugfix ignore F0 exceptions on broadcasts ([#87](https://github.com/ZIMO-Elektronik/DCC/issues/87))

## 0.42.0
- `tx::CrtpBase` stores packets as either bytes or timings ([#57](https://github.com/ZIMO-Elektronik/DCC/issues/57))
- Add `bidi::Dissector` ([#59](https://github.com/ZIMO-Elektronik/DCC/issues/59))
- Add `DCC_STANDARD_COMPLIANCE` CMake option ([#78](https://github.com/ZIMO-Elektronik/DCC/issues/78))
- Bugfix receiver sends channel 1 replies to broadcast packets ([#60](https://github.com/ZIMO-Elektronik/DCC/issues/60))
- Bugfix CV29:0 did not work with consist ([#68](https://github.com/ZIMO-Elektronik/DCC/issues/68))
- Bugfix CV short access for CV23/24 ([#69](https://github.com/ZIMO-Elektronik/DCC/issues/69))
- Bugfix idle packet iterator not updated ([#71](https://github.com/ZIMO-Elektronik/DCC/issues/71))
- Bugfix accessory address encoding ([#74](https://github.com/ZIMO-Elektronik/DCC/issues/74))
- Bugfix standard compliant CV access ([#75](https://github.com/ZIMO-Elektronik/DCC/issues/75))
- Bugfix length check packets ([#77](https://github.com/ZIMO-Elektronik/DCC/issues/77))
- Bugfix consist control decoding ([#82](https://github.com/ZIMO-Elektronik/DCC/issues/82))

## 0.41.1
- Update to ZTL 0.21.0

## 0.41.0
- Add workaround for transmitting long consist addresses ([#53](https://github.com/ZIMO-Elektronik/DCC/issues/53))
- Rename `IdleSystem` to `Idle` address (255 no longer used for anything but idle)

## 0.40.4
- Bugfix tip-off search time corresponds to that of the first search packet ([#50](https://github.com/ZIMO-Elektronik/DCC/issues/50))
- Bugfix place `rmt_dcc_encoder_reset` in IRAM_ATTR

## 0.40.3
- Bugfix minimum CMake version set in `static_math` no longer supported by CMake 4.0.0

## 0.40.2
- Ignore `-Warray-bounds` for `decode_address`

## 0.40.1
- Add boolean return value to `bytes` and `packet` methods of `tx::CrtpBase`

## 0.40.0
- Add `size` and `capacity` methods to `tx::CrtpBase`
- Remove async CV bit operations
- Async CV operations are only used in service mode
- Add `BasicAccessory` and `ExtendedAccessory` address
- Rename `Short` to `BasicLoco` address
- Rename `Long` to `ExtendedLoco` address

## 0.39.0
- Bugfix disable LOGON_ENABLE after SELECT ([#38](https://github.com/ZIMO-Elektronik/DCC/issues/38))

## 0.38.1
- Remove `zimo_id`
- Add `DCC_MANUFACTURER_ID` definition
- Bugfix CMake always includes tests

## 0.38.0
- Rename `rx::CrtpBase::cutoutChannel1` to `rx::CrtpBase::biDiChannel1` to match `tx`
- Rename `rx::CrtpBase::cutoutChannel2` to `rx::CrtpBase::biDiChannel2` to match `tx`

## 0.37.0
- Add `dcc::Address` overloads of `make_*_packet` functions
  - Allows to e.g. send address 100-127 as type `Long`
- Add `DCC_TX_MIN_BIDI_BIT_TIMING` definition
- Add `DCC_TX_MAX_BIDI_BIT_TIMING` definition

## 0.36.0
- Add speed, direction and functions instruction
- Bugfix no CV manipulation on consist address ([#26](https://github.com/ZIMO-Elektronik/DCC/issues/26))

## 0.35.3
- Bugfix typo in `decode_instruction` results in incorrect decoding ([#27](https://github.com/ZIMO-Elektronik/DCC/issues/27))

## 0.35.2
- Ignore `-Warray-bounds` for `decode_address`

## 0.35.1
- Bugfix POM only ever acknowledged once ([#15](https://github.com/ZIMO-Elektronik/DCC/issues/15))
- Bugfix operator precedence ([#24](https://github.com/ZIMO-Elektronik/DCC/issues/24))

## 0.35.0
- Add `dcc::Packet` and `std::span` overloads to `decode_address`
- Add `dcc::Packet` and `std::span` overloads to `decode_instruction`
- Block `rx::CrtpBase::execute` during BiDi cutout
- Bugfix POM ID0 datagrams may only be sent in BiDi cutouts following CV access commands ([#15](https://github.com/ZIMO-Elektronik/DCC/issues/15))

## 0.34.0
- Add datagram method to `rx::bidi::CrtpBase` to queue dyn (ID7) datagrams
- Replace `int32_t` direction (1, -1) with `bool` (1, 0)
- Remove decoders `emergencyStop` API and replace it with `speed(-1)`
- Add `Direction` and `Speed` enumerations
- Rename `bidi::Speed` to `bidi::Kmh` to avoid ambiguity
- Rename `tx::Config::preamble_bits` to `num_preamble` to match RMT configuration

## 0.33.1
- Add `DCC_TX_MAX_PREAMBLE_BITS` definition

## 0.33.0
- Limit number of preamble bits of RMT encoder to 30
- Rename `dcc_encoder_config_t::cutoutbit_duration` to `bidibit_duration`
- Remove optional mduEntry
- Bugfix standard compliant CV28
  - Logon must be enabled by CV28:7 and ignores CV28:1 and CV28:0
- Bugfix standard compliant [RCN-217](https://normen.railcommunity.de/RCN-217.pdf)
  - Respond with active address in channel 1 (instead of just primary)
- Bugfix standard compliant [RCN-218](https://normen.railcommunity.de/RCN-218.pdf)
  - Logon address is only temporary

## 0.32.0
- Individual timings for namespace `dcc::rx` and `dcc::tx`
- Move `time2bit` to namespace `dcc::rx`
- Bugfix RMT encoder [#13032](https://github.com/espressif/esp-idf/issues/13032)

## 0.31.0
- Changes to namespace `dcc::tx`
  - Rename `raw2timings` to `bytes2timings`
  - Rename `CrtpBase::raw` to `CrtpBase::bytes`

## 0.30.0
- Use `speed` instead of `notch`
- Update to ZTL 0.18.0

## 0.29.1
- Don't receive packets <=3 bytes

## 0.29.0
- Standardize tip-off search (use broadcast XF2 instead of reserved address 253)
- Standardize track voltage datagram (5V offset)

## 0.28.1
- Remove arbitrary RMT preamble limit

## 0.28.0
- More sophisticated packet
- `// [[fallthrough]];` not recognized by GCC

## 0.27.1
- Dependencies can be provided externally

## 0.27.0
- API change to transmitBiDi

## 0.26.2
- API changes to bytewise CV read

## 0.26.1
- Bugfix QoS datagram not written to deque

## 0.26.0
- API changes to bitwise CV read

## 0.25.0
- BiDi dyn datagrams get added from execute method
- Add BiDi temperature datagram (ID7, subindex 26)
- CV15/16 the values 0 can no longer activate the lock

## 0.24.1
- `Short` and `Long` addresses are considered equal if their values are
- `make_*_packet` functions
- Bugfix QoS datagram wasn't thread safe

## 0.24.0
- Rename `serviceMode` to `serviceModeHook`

## 0.23.0
- `time2bit` returns `Bit` enum instead of `std::optional` (overhead is pretty significant)

## 0.22.2
- Use CPM.cmake

## 0.22.1
- Bugfix service mode does not ignore idle packets

## 0.22.0
- Add consist control

## 0.21.4
- Top two bits of CV17 must always be set

## 0.21.3
- Update to ZTL 0.16.0

## 0.21.2
- Bugfix tip-off search is restarted if track voltage fails

## 0.21.1
- LOGON_ASSIGN CRC must be calculated before 6/8 encoding

## 0.21.0
- Mainline [RCN-218](https://normen.railcommunity.de/RCN-218.pdf)
- LOGON_ENABLE does not have CRC
- SELECT uses 6/8 encoding

## 0.20.1
- Add proprietary CV20

## 0.20.0
- Minimal implementation of (crippled) [RCN-218](https://normen.railcommunity.de/RCN-218.pdf)
- Update to ZTL 0.15.0

## 0.19.0
- Update to ZTL 0.14.0
- [Semantic versioning](https://semver.org)
- Renamed concept Impl to Decoder
- Renamed namespace receive to rx

## 0.18
- Update to ZTL 0.13

## 0.17
- Update to ZTL 0.12

## 0.16
- Allow bit verify and bit write in operations mode

## 0.15
- Set CV29:5 in short form of configuration variable access

## 0.14
- Direction bits (CV29:1 and CV19:7)

## 0.13
- Receive must clear packet_end_ immediately

## 0.12
- Increase deque size to 31

## 0.11
- Non-linear scaling for 14 and 28 speed steps (minimum speed is equal with 126 speed steps)

## 0.10
- Make count variables size_t (for performance reasons)

## 0.9
- Removed CMake exports
- Update to ZTL 0.11

## 0.8
- Default paged mode index register to 1

## 0.7
- Bugfix `Short` addresses must also work in CV17/18

## 0.6
- Added register mode

## 0.5
- Removed rolling stock search
- Bugfix function group command must also respect exception for F0

## 0.4
- Stretched 0 bits are no longer mistaken for 1 bits

## 0.3
- New service mode which does not rely on preventing optimizations

## 0.2
- CV28:6 high-current BiDi support

## 0.1
- First release