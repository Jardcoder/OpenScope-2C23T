#pragma once

#include "app_config.h"

#include <stdint.h>

enum {
    BOOTLOADER_BASE = 0x08000000u,
    BOOTLOADER_SIZE = APP_BASE_ADDR - BOOTLOADER_BASE,
};

#if HW_TARGET_HW40
#define BOOTLOADER_FILE_NAME "boot_hw4.bin"
#define BOOTLOADER_FAT_NAME "BOOT_HW4BIN"
#define BOOTLOADER_FAT_INFO_NAME "BOOT_HW4TXT"
#else
#define BOOTLOADER_FILE_NAME "boot_old.bin"
#define BOOTLOADER_FAT_NAME "BOOT_OLDBIN"
#define BOOTLOADER_FAT_INFO_NAME "BOOT_OLDTXT"
#endif

// The stock firmware keeps its persistent configuration (including the scope
// bias and gain calibration tables) in the 2 KiB page below OpenScope's settings
// page. OpenScope never writes it; the settings menu can copy it to the FAT
// volume so the unit's own calibration values can be read (see
// usb_msc_export_stock_config). That layout is verified only on HW4.0 with
// stock firmware 2.1.0.
enum {
    STOCK_CONFIG_BASE = 0x080FF000u,
    STOCK_CONFIG_SIZE = 0x00000800u,
    STOCK_CONFIG_SIGNATURE = 0x12345678u,
    STOCK_CONFIG_SIGNATURE_END = 0x15Cu,
};

#define STOCK_CONFIG_FILE_NAME "stockcfg.bin"
#define STOCK_CONFIG_FAT_NAME "STOCKCFGBIN"
#define STOCK_CONFIG_FAT_INFO_NAME "STOCKCFGTXT"

uint8_t bootloader_readable(void);
uint8_t bootloader_vectors_valid(const uint8_t *data);
const uint8_t *bootloader_source(void);
uint32_t bootloader_crc32(const uint8_t *data, uint32_t len);
uint16_t bootloader_describe(char *out, uint16_t capacity, uint32_t crc, const char *version);
const uint8_t *stock_config_source(void);
// Bit 0: signature at offset 0, bit 1: signature at STOCK_CONFIG_SIGNATURE_END.
uint8_t stock_config_signatures(const uint8_t *page);
uint16_t stock_config_describe(char *out, uint16_t capacity, uint32_t crc, const char *version,
                               uint8_t signatures);
