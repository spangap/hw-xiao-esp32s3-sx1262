# hw-xiao-esp32s3-sx1262 — Seeed XIAO ESP32S3 + Wio-SX1262 board HAL

**hw-xiao-esp32s3-sx1262** is the board-support straddle for the **Seeed XIAO ESP32S3 +
Wio-SX1262 kit** — a thumb-sized ESP32-S3 LoRa mesh node built from a **XIAO
ESP32S3** (ESP32-S3R8: 8 MB flash, 8 MB **octal** PSRAM) mated with a Seeed
**Wio-SX1262** module over the kit's board-to-board (B2B) connector, carrying one
Semtech **SX1262** on the XIAO's hardware-SPI bus. It makes the board usable by
an application: it owns the LoRa CS park and publishes the board's pin map and
hardware tuning as Kconfig. Board reference:
<https://www.seeedstudio.com/Wio-SX1262-with-XIAO-ESP32S3-p-5982.html>.

It is a **non-buildable** component — it decides nothing about what the device
*does*. A buildable assembler (`reticulous/reticulous`) adds it and inherits the
board: `spangap build reticulous/reticulous --with spangap/hw-xiao-esp32s3-sx1262`. The
mesh stack, the IP/web platform, `app_main`, the partition layout, the update
story and the browser SPA all come from the buildable and its other straddles —
not from here.

This board has no color LCD, GNSS or SD card wired: it builds **headless**
automatically (there is no LCD straddle in its dependency set, so nothing pulls
in `spangap-lcd`). Only LoRa is brought up.

## ⚠️ Verify before trusting

The pin map below was assembled from the community `seeed_xiao_s3` Meshtastic
variant and the RadioLib B2B-connector notes, **not** from a board in hand.
Confirm against your actual unit before an RF or partition run:

- **Kit vs. header board.** These pins are for the **kit** whose XIAO and
  Wio-SX1262 join over the **B2B connector** (Seeed p-5982). The separately-sold
  Wio-SX1262 *header* board routes the radio to different XIAO pins — do not mix
  the two pinouts.
- **LoRa pin map.** Taken from the `seeed_xiao_s3` variant. Re-check every
  `CONFIG_LORA*` pin if your unit is a different revision.
- **Flash size.** The XIAO ESP32S3 is 8 MB flash / 8 MB octal PSRAM
  (ESP32-S3R8). If your module differs, adjust `CONFIG_ESPTOOLPY_FLASHSIZE_*`
  and `CONFIG_SPANGAP_MAX_FIRMWARE_KB` in `straddle.yaml` together.

## What it does, and how it fits

The board contributes one hook that the buildable's generated init dispatcher
calls. There is nothing to call by hand: if the straddle is in the build, the
board comes up automatically.

| Hook | Band | Present when | Brings up |
|---|---|---|---|
| `XiaoSx1262Board::onStart` | start | always | LoRa CS park HIGH |

`onStart` runs in the `start:` band, **before** `spangapInit()`. It is
bare-hardware bring-up: it parks the SX1262's CS line HIGH so the radio does not
drive MISO before `loraInit()` (in [iface-lora](../iface-lora)) claims the pin.
There is no `init:`-band companion — there is no on-device UI in this build. The
board has no gated peripheral power rail (unlike the Heltec V4's Vext), so unlike
that board there is nothing else to power up at boot.

The LoRa radio engine, the IP/web platform and the mesh stack are owned by other
straddles ([iface-lora](../iface-lora), [spangap-core](../spangap-core),
[spangap-net](../spangap-net), [rns](../rns)); this board only supplies the
SX1262's pins (below) and the CS glue.

## Board identity (`detect_hw`)

`esp-idf/src/detect.cpp` answers one question about this board: it returns
`"hw-xiao-esp32s3-sx1262"` when the hardware under the firmware is this board, and NULL when
it is not. What it asks:

8 **or** 16 MB flash — the Wio-SX1262 kit fits the base module and the Plus alike,
so the size only rules out the 4 MB boards — then an SX1262 answering on the XIAO
LoRa header. Passive reads only; no rail is driven.

spangap-core calls it before the first `onStart()` — the last moment no bus is
claimed — and **halts the device awake** when the answer disagrees with the board
this image was built for, since every pin map here would then belong to someone
else's hardware. The confirmed answer is published as `sys.hw` and announced on
the console as `build: hw hw-xiao-esp32s3-sx1262`. flashmon's standalone detector carries a
hand-kept copy of the same function, renamed `detect_hw_xiao_esp32s3_sx1262`, to identify a chip
whose firmware is unknown; change one, change the other. See
[spangap-core/docs/init.md](../spangap-core/docs/init.md) and
[flashmon/docs/detect.md](../flashmon/docs/detect.md).

## Hardware & pin map

Seeed **XIAO ESP32S3** module (8 MB flash, 8 MB **octal** PSRAM, selected via
`CONFIG_SPIRAM_MODE_OCT`). A single SX1262 LoRa modem sits on **SPI host 2**, on
the XIAO's hardware-SPI bus, separate from the flash bus.

### LoRa SX1262 (owned by iface-lora, pins published here)

| Signal | GPIO | | Signal | GPIO |
|---|---|---|---|---|
| NSS / CS | 41 | | RST | 42 |
| SCK | 7 | | BUSY | 40 |
| MOSI | 9 | | DIO1 | 39 |
| MISO | 8 | | RX-enable | 38 |

The SX1262 drives **DIO2** as its own RF antenna switch
(`CONFIG_LORA0_DIO2_RF_SWITCH=y`) and **DIO3** supplies the 1.8 V TCXO
(`CONFIG_LORA0_TCXO_MV=1800`). The kit additionally gates the receive path with
an external **RX-enable** GPIO (`CONFIG_LORA0_RFSW_RX_PIN=38`); there is no
TX-enable line (DIO2 handles the transmit side). One radio
(`CONFIG_LORA_COUNT=1`), `CONFIG_LORA0_RADIO_SX1262=y`.

### Memory / flash (published from `kconfig:`)

A non-buildable straddle has no `sdkconfig.defaults` of its own — it would be
ignored under `--with` — so every value that describes this hardware is
published from `straddle.yaml`'s `kconfig:` block and consumed by the owning
straddle / IDF:

| Key | Value | Why |
|---|---|---|
| `CONFIG_ESPTOOLPY_FLASHSIZE_8MB` | `y` | 8 MB flash (ESP32-S3R8) |
| `CONFIG_SPANGAP_MAX_FIRMWARE_KB` | `4096` | state floor at 4 MB: the ~2.5 MB reticulous binary fits the ~3.6 MB `app` slot below it with ~1.1 MB margin; `/state` fills the remaining 4 MB. Without it `app` eats all 8 MB — leaving **no `/state`** |
| `CONFIG_SPIRAM_MODE_OCT` | `y` | the S3R8 carries 8 MB PSRAM in **octal** mode |

Unlike the quad-PSRAM Heltec V4 / Nibble Zero, the platform's usual octal-PSRAM
assumption holds on this board.

## Storage variables

This board defines no storage keys of its own. Runtime LoRa parameters live at
`s.lora.*` ([iface-lora](../iface-lora)).

## Dependencies

- [spangap-core](../spangap-core) — base runtime (storage, log, CLI, fs, ITS).
- [iface-lora](../iface-lora) — owns the SX1262 radio engine; this board parks
  its CS and supplies its pins via Kconfig.

## Read next

- [INTERNALS.md](INTERNALS.md) — the CS-park bring-up, the start-band ordering
  rule, and the board pitfalls.
