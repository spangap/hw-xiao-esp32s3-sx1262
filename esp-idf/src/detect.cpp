/**
 * detect.cpp — is the hardware under this firmware a Seeed XIAO ESP32-S3 with
 * the SX1262 LoRa kit?
 *
 * The board's one self-assertion. A bare XIAO has no peripheral to anchor on, so
 * the radio IS the anchor: this kit is a XIAO with an SX1262 wired to a known
 * header, and nothing else about the module distinguishes it.
 *
 * See hw-lilygo-tdeck/esp-idf/src/detect.cpp for the contract both callers hold
 * it to, and detect_probe.h for why flashmon's detector carries a hand-kept copy
 * (as `detect_hw_xiao_esp32s3_sx1262`).
 *
 * Passive throughout — no rail to drive, nothing but bus reads.
 */
#include "detect_probe.h"
#include "xiaosx1262.h"

/* LoRa header (straddle.yaml's CONFIG_LORA0_*, written out: those symbols only
 * exist when iface-lora is staged, and this must probe without it). */
#define DETECT_LORA_SCK    7
#define DETECT_LORA_MOSI   9
#define DETECT_LORA_MISO   8
#define DETECT_LORA_CS    41
#define DETECT_LORA_RST   42
#define DETECT_LORA_BUSY  40

extern "C" const char* detect_hw(void)
{
    /* The base module is 8 MB and the Plus is 16 MB, and both take this kit —
     * so the size rules out the 4 MB boards and settles nothing else. */
    if (!detect_flash_mb(8) && !detect_flash_mb(16)) return NULL;

    if (!detect_radio_is(DETECT_LORA_SCK, DETECT_LORA_MOSI, DETECT_LORA_MISO,
                         DETECT_LORA_CS, DETECT_LORA_RST, DETECT_LORA_BUSY, "sx1262")) {
        detect_dbg("no SX1262 on the XIAO LoRa header");
        return NULL;
    }

    detect_found("hw_xiao_esp32s3_sx1262");
    return "hw-xiao-esp32s3-sx1262";
}
