/**
 * xiaosx1262.h — Seeed XIAO ESP32S3 + Wio-SX1262 board support for reticulous.
 *
 * The board is a Seeed XIAO ESP32S3 (ESP32-S3R8: 8 MB flash, 8 MB *octal*
 * PSRAM) mated with the Seeed Wio-SX1262 module over the kit's board-to-board
 * (B2B) connector, carrying one Semtech SX1262 on the XIAO's hardware-SPI bus.
 * This first cut wires only the radio — no on-device UI, no GNSS, no SD card
 * (the "no LCD for now" build). See xiaosx1262.cpp for the implementation and
 * the board reference:
 * https://www.seeedstudio.com/Wio-SX1262-with-XIAO-ESP32S3-p-5982.html
 *
 * What this module provides:
 *   - The always-on board bring-up entry point XiaoSx1262Board::onStart().
 *
 * The board has no gated peripheral power rail (unlike the Heltec V4's Vext), so
 * there is no board-owned power pin here. The SX1262's pins
 * (NSS/SCK/MOSI/MISO/RST/BUSY/DIO1, TCXO, DIO2 RF switch, RX-enable) are NOT
 * wired here: they belong to iface-lora's CONFIG_LORA* knobs, set as board
 * VALUES in this straddle's straddle.yaml `kconfig:` block.
 */
#pragma once

#include "sdkconfig.h"
#include "service.h"

#define BOARD_NAME              "Seeed XIAO ESP32S3 + Wio-SX1262"

/**
 * Board bring-up, as a registered Service. XiaoSx1262Board::onStart is the
 * always-on hardware bring-up: it parks the LoRa radio's CS line HIGH so the
 * SX1262 doesn't drive MISO before the LoRa interface claims it. It runs in the
 * start band, before spangapInit(). There is no on-device UI in this build, so
 * there is no onInit companion.
 */
class XiaoSx1262Board : public Service {
public:
    void onStart() override;
};
