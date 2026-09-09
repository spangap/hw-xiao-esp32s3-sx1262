# hw-xiao-esp32s3-sx1262 — INTERNALS

Maintainer reference for the Seeed XIAO ESP32S3 + Wio-SX1262 board HAL. For what
the straddle is and how to build with it, read [README.md](README.md) first.

## 1. Bring-up: the chip-select park, and why it runs in the `start:` band

The only firmware this straddle owns is `XiaoSx1262Board::onStart`
([esp-idf/src/xiaosx1262.cpp](esp-idf/src/xiaosx1262.cpp)). It configures the
SX1262's chip-select (`CONFIG_LORA0_CS_PIN`, GPIO 41) as an output and drives it
HIGH — deselected — so the radio does not drive the shared MISO line before
`loraInit()` (in [iface-lora](../iface-lora)) claims the SPI pins.

It runs in the `start:` band, **before** `spangapInit()`, because the radio must
be parked before any SPI bus setup touches those pins. The dispatcher that calls
it is generated into the `reticulous/reticulous` buildable from this straddle's
`services:` declaration — there is no hand-written `app_main` here.

The chip-select park is guarded by `#if defined(CONFIG_LORA0_CS_PIN)`, so the source still
compiles if the board is ever staged without `iface-lora` (the symbol is defined
only when that straddle is in the build).

Unlike the Heltec V4 there is **no** Vext-style peripheral power rail to bring
up, and unlike the T-Deck the SX1262 is on its own SPI bus (not shared with the
flash or an SD card), so there is no power sequencing and no shared-bus probe to
race — the chip-select park is the whole of bring-up.

## 2. Everything else is Kconfig VALUES, not sources

A board straddle is **non-buildable**: a `sdkconfig.defaults` here would be
ignored under `--with`. So the hardware profile lives entirely in
`straddle.yaml`'s `kconfig:` block, collected into the buildable's staged
fragments. Two groups:

- **Memory** — `CONFIG_ESPTOOLPY_FLASHSIZE_8MB`, `CONFIG_SPIRAM_MODE_OCT`,
  `CONFIG_SPANGAP_MAX_FIRMWARE_KB=6144`. These are values for symbols the
  platform/IDF own. The firmware floor keeps a `/state` partition alive on the
  8 MB chip (see README's memory table): a 6 MB floor yields a ~5.2 MB `app`
  slot — enough for a full build (lxmproxy, lxmf, nomad, rnsh, the browser SPA) at
  ~3.2 MB — and leaves 2 MB for `/state`.
- **LoRa** — the `CONFIG_LORA*` pins and radio flags, owned by
  [iface-lora](../iface-lora). This board only supplies values; it defines no
  new symbols.

## 3. The RF switch: DIO2 *and* an external RX-enable

The kit runs the SX1262's antenna path two ways at once, and both are wired here:

- `CONFIG_LORA0_DIO2_RF_SWITCH=y` — the chip drives **DIO2** as its own antenna
  T/R switch. iface-lora applies this after `begin()` via
  `setDio2AsRfSwitch(true)` (SX126x only).
- `CONFIG_LORA0_RFSW_RX_PIN=38` — an external **RX-enable** GPIO that gates the
  receive path. iface-lora installs it before `begin()` via
  `Module::setRfSwitchPins(rxEn, RADIOLIB_NC)`; there is no TX-enable line, so
  the TX slot stays `RADIOLIB_NC` (its Kconfig default `-1`).

The two are complementary, not redundant: DIO2 is a chip pin auto-toggled by the
SX1262, while GPIO 38 is an MCU GPIO RadioLib toggles in software on RX/TX/idle
transitions. This mirrors the `seeed_xiao_s3` Meshtastic variant
(`SX126X_DIO2_AS_RF_SWITCH` + `SX126X_RXEN 38`, `SX126X_TXEN` unconnected).

## 4. Sourcing & pitfalls

The pin map and memory profile were reconstructed from the community
`seeed_xiao_s3` Meshtastic variant and the RadioLib B2B-connector notes
(jgromes/RadioLib discussion #1361), **not** from a board in hand. Nobody has
flashed reticulous on this kit through this straddle yet. Known things to confirm
on real hardware:

- **Kit vs. header board.** These pins are for the B2B-connector **kit**
  (p-5982). The Wio-SX1262 *header* board routes the radio to the XIAO's outer
  header (CS 5, RST 3, DIO1 2, BUSY 4) — a different pinout. Don't cross them.
- **RX-enable necessity.** GPIO 38 is driven because the reference variant drives
  it; if a revision omits the external LNA gate, the pin is a harmless output.
  Re-verify against a real unit before trusting RX sensitivity numbers.
- **SPI host.** `CONFIG_LORA_SPI_HOST=2` (FSPI/SPI2) is the XIAO's hardware-SPI
  peripheral; any free host works since the radio is on its own bus.
