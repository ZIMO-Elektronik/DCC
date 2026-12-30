# DCC

[![build](https://github.com/ZIMO-Elektronik/DCC/actions/workflows/build.yml/badge.svg)](https://github.com/ZIMO-Elektronik/DCC/actions/workflows/build.yml) [![tests](https://github.com/ZIMO-Elektronik/DCC/actions/workflows/tests.yml/badge.svg)](https://github.com/ZIMO-Elektronik/DCC/actions/workflows/tests.yml) [![release](https://github.com/ZIMO-Elektronik/DCC/actions/workflows/release.yml/badge.svg)](https://github.com/ZIMO-Elektronik/DCC/actions/workflows/release.yml) [![license](https://img.shields.io/github/license/ZIMO-Elektronik/DCC)](https://github.com/ZIMO-Elektronik/DCC/raw/master/LICENSE)

<img src="https://github.com/ZIMO-Elektronik/DCC/raw/master/data/images/logo.gif" align="right"/>

DCC is an acronym for [Digital Command Control](https://en.wikipedia.org/wiki/Digital_Command_Control), a standardized protocol for controlling digital model railways. This C++ library of the same name contains **platform-independent** code to either decode (decoder) or generate (command station) a DCC signal on the track. For both cases, a typical microcontroller timer with microsecond precision is sufficient for implementing a receiver or transmitter class. Also included, but not platform-independent, is an encoder for the [ESP32 RMT](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/rmt.html) peripherals.

The implementation provided here is used in the following products:
- Command stations
  - [ZIMO KLUG](https://www.zimo.at/web2010/products/KLUG_EN.htm)
  - [Open|Remise S3Main](https://openremise.at)
- Decoders
  - [ZIMO small-](https://www.zimo.at/web2010/products/ms-sound-decoder_EN.htm) and [large-scale MS decoders](https://www.zimo.at/web2010/products/ms-sound-decoder-grossbahn_EN.htm)
  - [ZIMO MN decoders](https://www.zimo.at/web2010/products/mn-nicht-sound-decoder_EN.htm)
  - [ZIMO FS decoders](https://www.zimo.at/web2010/products/funktionsdecoder_EN.htm)

<details>
  <summary>Table of Contents</summary>
  <ol>
    <li><a href="#protocol">Protocol</a></li>
      <ul>
        <li><a href="#deviations-from-the-standard">Deviations from the Standard</a></li>
      </ul>
    <li><a href="#features">Features</a></li>
    <li><a href="#getting-started">Getting Started</a></li>
      <ul>
        <li><a href="#prerequisites">Prerequisites</a></li>
        <li><a href="#installation">Installation</a></li>
        <li><a href="#build">Build</a></li>
      </ul>
    <li><a href="#usage">Usage</a></li>
      <ul>
        <li><a href="#receiver-1">Receiver</a></li>
        <li><a href="#transmitter-1">Transmitter</a></li>
        <li><a href="#esp32-rmt-encoder-1">ESP32 RMT Encoder</a></li>
      </ul>
  </ol>
</details>

## Protocol
The DCC protocol is defined by various standards published by the [National Model Railroad Association (NMRA)](https://www.nmra.org/) and the [RailCommunity](https://www.vhdm.at/). The standards are mostly consistent and we have attempted to match the English and German standards in the table below. However, if you can read German, we recommend that you stick to the RCN standards as they are updated more frequently.

| NMRA (English)                                                                                                                                                                       | RailCommunity (German)                                                                                                 |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------- |
| [S-9.1 Electrical Standards for Digital Command Control](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/s-9.1_electrical_standards_for_digital_command_control.pdf) | [RCN-210 DCC-Protokoll Bit-Übertragung](https://normen.railcommunity.de/RCN-210.pdf)                                   |
| [S-9.2 Communications Standards For Digital Command Control, All Scales](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/s-92-2004-07.pdf)                           | [RCN-211 DCC-Protokoll Paketstruktur, Adressbereiche und globale Befehle](https://normen.railcommunity.de/RCN-211.pdf) |
| [S-9.2.1 DCC Extended Packet Formats](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/s-9.2.1_dcc_extended_packet_formats.pdf)                                       | [RCN-212 DCC-Protokoll Betriebsbefehle für Fahrzeugdecoder](https://normen.railcommunity.de/RCN-212.pdf)               |
| [S-9.2.1 DCC Extended Packet Formats](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/s-9.2.1_dcc_extended_packet_formats.pdf)                                       | [RCN-213 DCC-Protokoll Betriebsbefehle für Zubehördecoder](https://normen.railcommunity.de/RCN-213.pdf)                |
| [S-9.2.1 DCC Extended Packet Formats](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/s-9.2.1_dcc_extended_packet_formats.pdf)                                       | [RCN-214 DCC-Protokoll Konfigurationsbefehle](https://normen.railcommunity.de/RCN-214.pdf)                             |
| [S-9.2.3 Service Mode For Digital Command Control, All Scales](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/S-9.2.3_2012_07.pdf)                                  | [RCN-216 DCC-Protokoll Programmierumgebung](https://normen.railcommunity.de/RCN-216.pdf)                               |
| [S-9.3.2 Bi-Directional Communication](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/s-9.3.2_bi-directional_communication.pdf)                                     | [RCN-217 RailCom DCC-Rückmeldeprotokoll](https://normen.railcommunity.de/RCN-217.pdf)                                  |
| [S-9.2.1.1 Advanced Extended Packet Formats](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/s-9.2.1.1_advanced_extended_packet_formats.pdf)                         | [RCN-218 DCC-Protokoll DCC-A – Automatische Anmeldung](https://normen.railcommunity.de/RCN-218.pdf)                    |
| [S-9.2.2 Configuration Variables For Digital Command Control, All Scales](https://www.nmra.org/sites/default/files/standards/sandrp/DCC/S/s-9.2.2_decoder_cvs_2012.07.pdf)           | [RCN-225 DCC-Protokoll Konfigurationsvariablen](https://normen.railcommunity.de/RCN-225.pdf)                           |

## Deviations from the Standard
- The consist control command requires **two identical** programming packets to program CV19 although this is not required by either [RCN-212](#protocol) (chapter 2.4.1) or [S-9.2.1](#protocol) (chapter 2.3.1.4).
- Writing an address to CV1 automatically clears CV29:5. Strictly speaking, this is not a deviation from the standard, as [RCN-225](#protocol) explicitly permits this behavior.
- **All** CV access short form commands require **two identical** programming packets, although CV23 and 24 are theoretically excluded by [RCN-214](#protocol) (chapter 3) and [S-9.2.1](#protocol) (chapter 2.3.7.2).
- [RCN-218](#protocol) specific
  - During logon, the decoder must be able to store 2 bytes central ID (CID), 1 byte session ID (SID), and 2 bytes logon address. By default this library uses CV273-277 in the BiDi CV page (CV31=0 and CV32=255). To change the addresses of these CVs use the CMake options `DCC_RX_LOGON_CID_CV_ADDRESS`, `DCC_RX_LOGON_SID_CV_ADDRESS`, and `DCC_RX_LOGON_ADDRESS_CV_ADDRESS`.

> [!NOTE]  
> Standards compliance can be enforced with the CMake option `DCC_STANDARD_COMPLIANCE`. However, this option is disabled by default.

## Features
- Platform-independent (apart from the ESP32 RMT encoder)
- Standard-compliant decoding within the bit duration tolerances
- Support for BiDi (RailCom), a bidirectional extension to the DCC protocol

### Receiver
- Configures itself based on its CV values
- Supports user-defined BiDi dynamic variables
- Supported instructions
  - Loco decoders ("Multi-Function")
    - Decoder control
      - Digital decoder reset :negative_squared_cross_mark:
      - Hard reset :negative_squared_cross_mark:
      - Factory test :negative_squared_cross_mark:
      - Set advanced addressing :negative_squared_cross_mark:
      - Decoder acknowledgement request :negative_squared_cross_mark:
    - Consist control
      - Set consist address :ballot_box_with_check:
    - Advanced operations
      - Speed, direction and functions :ballot_box_with_check:
      - Analog function group :ballot_box_with_check:
      - Special operating modes :ballot_box_with_check:
      - 128 speed step control :ballot_box_with_check:
    - Speed and direction :ballot_box_with_check:
    - Function group
      - F0-F4 :ballot_box_with_check:
      - F9-F12 :ballot_box_with_check:
      - F5-F8 :ballot_box_with_check:
    - Feature expansion
      - Binary state control long form :ballot_box_with_check:
      - Time and date :negative_squared_cross_mark:
      - System time :negative_squared_cross_mark:
      - Command station feature identification :negative_squared_cross_mark:
      - F29-F36 :negative_squared_cross_mark:
      - F37-F44 :negative_squared_cross_mark:
      - F45-F52 :negative_squared_cross_mark:
      - F53-F60 :negative_squared_cross_mark:
      - F61-F68 :negative_squared_cross_mark:
      - Binary state control short form :ballot_box_with_check:
      - F13-F20 :ballot_box_with_check:
      - F21-F28 :ballot_box_with_check:
    - CV access
      - Long form :ballot_box_with_check:
      - Short form :ballot_box_with_check:
      - XPOM :ballot_box_with_check:
    - DCC-A
      - LOGON_ENABLE :ballot_box_with_check:
      - SELECT
        - Read ShortInfo :ballot_box_with_check:
        - Read Block :ballot_box_with_check:
        - Write Block :negative_squared_cross_mark:
        - Set decoder internal status :negative_squared_cross_mark:
      - GET_DATA_* :ballot_box_with_check:
      - SET_DATA_* :negative_squared_cross_mark:
      - LOGON_ASSIGN :ballot_box_with_check:
  - Accessory decoders
    - Currently not supported :negative_squared_cross_mark:
  - Idle
    - Digital decoder idle :ballot_box_with_check:

### Transmitter
- Configurable preamble, bit durations and BiDi cutout
- Supports user-defined packets and transmission of raw bytes

### ESP32 RMT Encoder
- Configurable preamble, bit durations and BiDi cutout
- Only supports transmission of raw bytes

## Getting Started
### Prerequisites
- C++23 compatible compiler
- [CMake](https://cmake.org/) ( >= 3.25 )
- Optional
  - for building [Cypher](https://zimo-elektronik.github.io/DCC) catalog example
    - [Emscripten](https://emscripten.org) ( >= 5.0.5 )
  - for building [ESP32](https://www.espressif.com/en/products/socs/esp32) [RMT](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/rmt.html) encoder example
    - [ESP-IDF](https://github.com/espressif/esp-idf) ( >= 5.5.0 )
  - for building [STM32](https://www.st.com/en/microcontrollers-microprocessors/stm32-32-bit-arm-cortex-mcus.html) example
    - [arm-none-eabi-gcc](https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases) ( >= 14.1.0 )

### Installation
This library is meant to be consumed with CMake,

```cmake
# Either by including it with CPM
cpmaddpackage("gh:ZIMO-Elektronik/DCC@0.0.46.5")

# or the FetchContent module
FetchContent_Declare(
  DCC
  GIT_REPOSITORY "https://github.com/ZIMO-Elektronik/DCC"
  GIT_TAG v0.0.46.5)

target_link_libraries(YourTarget PRIVATE DCC::DCC)
```

or, on [ESP32 platforms](https://www.espressif.com/en/products/socs/esp32), with the [IDF Component Manager](https://docs.espressif.com/projects/idf-component-manager/en/latest/) by adding it to a `idf_component.yml` file.
```yaml
dependencies:
  zimo-elektronik/dcc:
    version: "0.0.46.5"
```

A number of [options](CMakeLists.txt) are provided to configure various sizes such as the receiver deque length or the maximum packet length. When RAM becomes scarce, deque lengths can be reduced. On the other hand, if the processing of the commands is too slow and cannot be done every few milliseconds, it can make sense to lengthen the deques and batch process several commands at once. Otherwise, we recommend sticking with the defaults.
```cmake
set(DCC_RX_DEQUE_SIZE
    8u
    CACHE STRING "" FORCE)
```

### Build
The library itself is header-only, so technically it can't be built. However, if run as top-level CMake project then, depending on the target platform, different examples can be built.

#### Cypher
Cypher (or DCCypher) is a kind of online catalog of available DCC commands and BiDi messages. It allows users to create packets and datagrams via a wizard and then visualizes them. The app is built using [ImGui](https://github.com/ocornut/imgui), [SDL2](https://github.com/libsdl-org/SDL) and [Emscripten](https://github.com/emscripten-core/emscripten). A hosted version of this app can be found [here](https://zimo-elektronik.github.io/DCC).
![cypher](https://github.com/ZIMO-Elektronik/DCC/raw/master/data/images/cypher.png)

#### Repl
Another example available on host platforms is the [REPL](https://en.wikipedia.org/wiki/Read%E2%80%93eval%E2%80%93print_loop). It allows a handful of commands to be sent from a simulated command station running in one thread to a simulated decoder running in another.
```sh
cmake -Bbuild
cmake --build build --target DCCRepl
```

Available commands can be listed by using `help`.
```sh
./build/examples/repl/DCCRepl
dcc> help
Commands available:

  help <command>                    This help message
  exit                              Quit the session
  history                           Show the history
  ! <history entry index>           Exec a command by index in the history

  address <Address [0-10239] [default:3]>
                                    Set address all commands are sent to
  analog_function <Channel [0-255]> <Value [0-255]>
                                    Analog Function
  binary_state <Binary state address [0-32767]> <State [0-1]>
                                    Binary State
  direction_speed <Direction [1 forward, 0 backward]> <Speed [0-127]>
                                    Set direction and speed
  f4-f0 <State [0b00000-0b11111]>   Functions F4-F0
  f8-f5 <State [0b00000-0b11111]>   Functions F8-F5
  read_cv_bit <CV address [0-1023]> <Bit> <Bit position [0-7]>
                                    Read CV bit
  read_cv_byte <CV address [0-1023]>
                                    Read CV byte
  read_cv_bytes <CV address [0-1023]>
                                    Read CV bytes
  write_cv_bit <CV address [0-1023]> <Bit> <Bit position [0-7]>
                                    Write CV bit
  write_cv_byte <CV address [0-1023]> <CV value [0-255]>
                                    Write CV byte
  write_cv_bytes <CV address [0-1023]> <CV value 0 [0-255]> <CV value 1 [0-255]> <CV value 2 [0-255]> <CV value 3 [0-255]>
                                    Write CV bytes
```

Set speed level 10 in the reverse direction by sending an "advanced operations speed packet".
```sh
dcc> direction_speed 0 10
dcc> Read CV byte 28==2
dcc> Address 3: set direction backward
dcc> Address 3: set speed 18
```

#### ESP32
On [ESP32 platforms](https://www.espressif.com/en/products/socs/esp32) examples from the [examples](https://github.com/ZIMO-Elektronik/DCC/raw/master/examples) subfolder can be built directly using the [IDF Frontend](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/tools/idf-py.html).

```sh
idf.py create-project-from-example "zimo-elektronik/dcc^0.0.46.5:esp32"
```

#### STM32
An example that runs on [STM32](https://www.st.com/en/microcontrollers-microprocessors/stm32-32-bit-arm-cortex-mcus.html) platforms is a decoder and command station pair for a [NUCLEO-H743ZI](https://www.st.com/en/evaluation-tools/nucleo-h743zi.html) development board.

```sh
cmake -Bbuild -GNinja -DARCH="-mcpu=cortex-m7 -mfloat-abi=hard" -DCMAKE_TOOLCHAIN_FILE=CMakeModules/cmake/toolchain-arm-none-eabi-gcc.cmake
cmake --build build --target DCCStm32Decoder DCCStm32CommandStation
```

<img src="https://github.com/ZIMO-Elektronik/DCC/raw/master/data/images/NUCLEO-H743ZI.png" width="50%" align="right"/>

This example builds two firmwares, one for the decoder (`DCCStm32Decoder.hex`) and one for the command station (`DCCStm32CommandStation.hex`). Both files must be flashed onto a development board each (e.g. with the [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html)).

Since this example simulates real transmission over a track, it is also **necessary to connect** the two **PE6** pins (P track) and the two **PE5** pins (N track) with each other. The command station uses the pins as outputs to send a DCC signal, the decoder uses the pins as inputs to receive the same signal again. The development board with command station firmware can be recognized by the permanently lit red LED.

During ongoing operation, the following steps are repeated in an endless loop:
1.  Accelerate loco "3" to speed step 42 in forward direction
2.  Turn on green LED
3.  Wait for 2s
4.  Set function F3 on loco "3"
5.  Turn on yellow LED
6.  Wait for 2s
7.  Stop loco "3"
8.  Turn off green LED
9.  Wait for 2s
10. Clear function F3 on loco "3"
11. Turn off yellow LED
12. Wait for 2s

There is also a virtual com port (baud rate 115200) on the micro USB plug (CN1) through which the sent/received commands can be monitored.

## Usage
### Receiver
To create a receiver (decoder) class it is necessary to derive from `dcc::rx::Base`. The class relies on [deducing **this**](https://cppreference.com/cpp/language/function#Explicit_object_parameter) to implement static polymorphism. The explicit object parameter in the base is checked with a concept called [Decoder](include/dcc/rx/decoder.hpp). This concept verifies that the following methods can be called from the base.
```cpp
#include <dcc/dcc.hpp>

struct Decoder : dcc::rx::Base {
  friend dcc::rx::Base; // Only necessary if methods called from base are private

private:
  // Set direction (1 forward, 0 backward)
  void direction(uint16_t addr, bool dir);

  // Set speed [-1, 255] (regardless of CV settings)
  void speed(uint16_t addr, int32_t speed);

  // Set function inputs
  void function(uint16_t addr, uint32_t mask, uint32_t state);

  // Set binary state
  void binaryState(uint16_t addr, uint16_t bin_addr, bool state);

  // Set analog function
  void analogFunction(uint16_t addr, uint8_t output, uint8_t value);

  // Enter or exit service mode
  void serviceModeHook(bool service_mode);

  // Generate current pulse as service ACK
  void serviceAck();

  // Transmit BiDi
  void transmitBiDi(std::span<uint8_t const> bytes);

  // Read CV bit
  bool readCv(uint32_t cv_addr, bool bit, uint32_t pos);

  // Read CV
  uint8_t readCv(uint32_t cv_addr, uint8_t byte = 0u);

  // Read CVs
  std::array<uint8_t, 4uz> readCvs(uint32_t cv_addr);

  // Write CV bit
  bool writeCv(uint32_t cv_addr, bool bit, uint32_t pos);

  // Write CV
  uint8_t writeCv(uint32_t cv_addr, uint8_t byte);

  // Write CVs
  std::array<uint8_t, 4uz> writeCvs(uint32_t cv_addr, std::span<uint8_t const> bytes);
};
```

Implementing the [Decoder](include/dcc/rx/decoder.hpp) concept alone is not enough to get a working receiver though. The following points are also necessary:
1. After instantiating the class, the `init` method must be called. This triggers the actual configuration and results in a series of CV read calls. Things like the primary address, the number of speed steps or whether BiDi is enabled is determined. These things are intentionally not done in the constructor in case the class is instantiated globally and the CVs aren't available at that point.
    ```cpp
    // Initializing the decoder is mandatory
    decoder.init();
    ```

2. The DCC signal on the track must be used as input. At the receiving end, decoding is done by measuring the time between two consecutive zero crossings of the signal. Typically this is done using the capture/compare unit of a hardware timer. The timer triggers a hardware interrupt in which the captured value must be read and passed to the `receive` method. `receive` expects a time in **microseconds**.
    ```cpp
    // Timer interrupt handler
    void isr() {
      auto const ccr{TIM->CCR};  // Read capture/compare register
      decoder.receive(ccr);      // Pass captured value in µs
    }
    ```

3. In order to keep the time in handler mode (interrupt context) as short as possible, received packets (with the exception of [RCN-218](#protocol) ones) are **not executed immediately**. For received packets to be executed, the `execute` method must be called **periodically**. This could either be done either inside a super-loop or, as in the snippet below, in an RTOS task.
    ```cpp
    // RTOS task
    void task(void*) {
      for (;;) {
        decoder.execute();
        vTaskDelay(pdMS_TO_TICKS(5u));
      }
    }
    ```

#### Optional
There are various optional methods that can be implemented if required. One example is asynchronous CV methods that contain a callback as the last parameter. These methods allow to return immediately and execute the callback at a later point in time. Another addition is the east-west direction according to [RCN-212](#protocol) special operating modes instruction.
```cpp
// Read CV asynchronously
void readCv(uint32_t cv_addr, uint8_t byte, std::function<void(uint8_t)> cb);

// Read CVs asynchronously
void readCvs(uint32_t cv_addr, std::function<void(std::array<uint8_t, 4uz>)> cb);

// Write CV bit asynchronously
void writeCv(uint32_t cv_addr, bool bit, uint32_t pos, std::function<void(bool)> cb);

// Write CV asynchronously
void writeCv(uint32_t cv_addr, uint8_t byte, std::function<void(uint8_t)> cb);

// Write CVs asynchronously
void writeCvs(uint32_t cv_addr, std::span<uint8_t const> bytes, std::function<void(std::array<uint8_t, 4uz>)> cb);

// Set east-west direction
void eastWestDirection(uint32_t addr, std::optional<bool> dir);
```

#### Phases
If the command station supports BiDi, each frame consists of a packet and a subsequent BiDi cutout.
![transmission](https://github.com/ZIMO-Elektronik/DCC/raw/master/data/images/transmission.png)

This distinction is important because the receiver prevents both
- commands from being executed during a cutout and
- datagrams from being sent during a command

> [!IMPORTANT]  
> That means the methods `execute`, `biDiChannel1` and `biDiChannel2` can only be called in their respective phase. If called outside of the phase, they return immediately.

#### BiDi
Most BiDi transmissions are managed by the base class itself. The only exception to this are the so-called `app:dyn` datagrams with ID7 (see chapter 5.5 of [RCN-217](#protocol) and 6.5 of [S-9.3.2](#protocol)). These datagrams contain dynamic variables, such as speed in km/h or mph, and must therefore be provided by the user. The `appDyn()` method can be used to place a datagram into the `app:dyn` queue.
```cpp
decoder.appDyn(dcc::bidi::Kmh{42});
```

> [!TIP]
> The quality of service (QoS) message is also an ID7 datagram. A getter is available.
> ```cpp
> decoder.appDyn(decoder.qos());
> ```

### Transmitter
As before for the receiver, for the transmitter (command station) we need to derive from a class, this time from `dcc::tx::Base` (or one of its aliases). There is another concept, this time called [CommandStation](include/dcc/tx/command_station.hpp), but its implementation is not mandatory. On the contrary, all methods are optional.
```cpp
#include <dcc/dcc.hpp>

struct CommandStation : dcc::tx::PacketsBase {
  friend dcc::tx::PacketsBase; // Only necessary if methods called from base are private

private:
  // Packet end
  void packetEnd();

  // BiDi start
  void biDiStart();

  // BiDi channel 1
  void biDiChannel1();

  // BiDi channel 2
  void biDiChannel2();

  // BiDi end
  void biDiEnd();

  // Write track outputs
  void trackOutputs(bool P, bool N);
};
```

Again, inheriting from the base class isn't sufficient:
1. After we have instantiated the class we must configure the track signal by calling the `init` method. The method takes `Config` as a parameter and lets us set the number of preamble bits, the bit durations and whether a BiDi cutout should be generated.
    ```cpp
    // Initializing the command station is mandatory
    command_station.init({.num_preamble = 17u,
                          .bit1_duration = 58u,
                          .bit0_duration = 100u,
                          .flags = {.bidi = true}});

    // Optionally, you can also specify the packet that should be sent as soon as the internal deque is empty (e.g. reset for service mode)
    command_station.init({.num_preamble = 17u,
                          .bit1_duration = 58u,
                          .bit0_duration = 100u,
                          .flags = {.bidi = false}},
                         dcc::make_reset_packet());
    ```

2. The DCC signal must be generated as output. A transmitter usually uses an H-bridge for this, in which the left and right sides are switched at dedicated times. The switching times are best maintained with a hardware timer interrupt. The times between the interrupts, i.e. the periods, correspond to the return value of the `transmit` method. Each time a new period is returned, the hardware timer must be reloaded with it. In order to comply with the standard timings, it is advisable to assign this interrupt a very high priority.
    ```cpp
    // Timer interrupt handler
    void isr() {
      auto const arr{command_station.transmit()};  // Get next timer period
      TIM->ARR = arr;                              // Set timer period register
    }
    ```

#### Packet vs. Timings
If you look at the signature of the transmitter base, you will see that it has a template parameter which can be either `dcc::Packet` or `dcc::tx::Timings`.
```cpp
template<typename T>
requires(std::same_as<T, Packet> || std::same_as<T, Timings>)
struct Base
```

This parameter determines whether the transmitter stores packets to be sent as bytes or as bit timings. The trade-off is simple, packets require **less RAM** but **more instructions** in the interrupt, timings require **more RAM** but **fewer instructions** in the interrupt.

> [!TIP]
> `dcc::tx::PacketsBase` and `dcc::tx::TimingsBase` are available as corresponding aliases.

#### BiDi Dissector
If enabled and implemented, the base class of the transmitter offers callbacks for the corresponding BiDi (RailCom) timings (e.g. `biDiChannel1`), but receiving the UART data itself is the **responsibility of the user**. Theoretically, two bytes can be read in channel 1 and up to eight bytes in channel 2. Unfortunately, decoding the UART data is very error-prone due to the crappy encoding and because the data itself is **context-sensitive**. For this reason, there is a separate `dcc::bidi::Dissector` class that can be used to iterate over the data. Dereferencing the iterator returns a [std::variant](https://www.cppreference.com/w/cpp/utility/variant.html) sum type of all possible datagrams.

Here is a snippet of some channel 1 and 2 feedback. Alternatively, the dissector can also be created with an address if the last packet is no longer available.
```cpp
// Last sent packet
dcc::Packet packet{0x03u, 0xA0u, 0xA3u};

// Received datagram
dcc::bidi::Datagram<> datagram{0x99u, 0xA5u, 0x59u, 0x2Eu, 0xD2u, 0x00u, 0x00u, 0x00u};

// Create dissector
Dissector dissector{datagram, packet};

// Iterate
for (auto const& dg : dissector)
  if (auto ack{get_if<dcc::bidi::Ack>(&dg)}) {
    // Use Ack here
  } if (auto adr_low{get_if<dcc::bidi::app::AdrLow>(&dg)}) {
    // Use app:adr_low data here
  } else if (auto dyn{get_if<dcc::bidi::app::Dyn>(&dg)}) {
    // Use app:dyn data here
  }
  // else if...
```

### ESP32 RMT Encoder
Similar to the other encoders of the [ESP-IDF](https://github.com/espressif/esp-idf) framework, the RMT encoder has only one function to create a new instance. For more information on how to use the encoder please refer to the [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/rmt.html) or the RMT example.
```c
#include <rmt_dcc_encoder.h>

dcc_encoder_config_t encoder_config{.num_preamble = 17u,
                                    .bidibit_duration = 60u,
                                    .bit1_duration = 58u,
                                    .bit0_duration = 100u,
                                    .endbit_duration = 58u - 24u,
                                    .flags{.level0 = false, .zimo0 = true}};
rmt_encoder_handle_t* encoder;
ESP_ERROR_CHECK(rmt_new_dcc_encoder(&encoder_config, &encoder));
```

The following members of `dcc_encoder_config_t` may require some explanation.

#### BiDi Bit Duration
`bidibit_duration` may be set to values between 57-61 to enable the generation of BiDi cutout bits prior to the next preamble. These four cutout bits would be sent in the background if the cutout was not active. The following graphic from [RCN-217](#protocol) visualizes these bits with a dashed line.
![BiDi cutout](https://github.com/ZIMO-Elektronik/DCC/raw/master/data/images/bidibit_duration.png)

#### End Bit Duration
Mainly due to a workaround of [esp-idf #13003](https://github.com/espressif/esp-idf/issues/13003) the `endbit_duration` can be adjusted independently of the bit1 duration. This allows the RMT transmission complete callback to be executed at the right time.

#### Flags
- `level0`  
  Value corresponds to the level of the first half bit.

- `zimo0`  
  Transmit 0-bit prior to preamble.