#include "bootloader.h"
#include "hw.h"

_Static_assert(BOOTLOADER_SIZE == (HW_TARGET_HW40 ? 0x7000u : 0x8000u),
               "Bootloader export must match the hardware application's entry point");

uint8_t bootloader_readable(void) {
    // Artery's SLIB_ENF and sector range are read-only; never unlock protection.
    if (REG32(FLASH_R_BASE + 0xCCu) & (1u << 3)) {
        uint32_t range = REG32(FLASH_R_BASE + 0xD0u);
        uint32_t start = range & 0x7FFu;
        uint32_t end = range >> 22;
        if (start > end || start < BOOTLOADER_SIZE / 2048u) {
            return 0;
        }
    }
    return 1;
}

static uint32_t bootloader_word(const uint8_t *data) {
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
        ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

uint8_t bootloader_vectors_valid(const uint8_t *data) {
    uint32_t sp = bootloader_word(data);
    uint32_t pc = bootloader_word(data + 4);
    return sp > 0x20000000u && sp <= 0x20038000u && !(sp & 3u) &&
        (pc & 1u) && (pc & ~1u) >= BOOTLOADER_BASE && (pc & ~1u) < APP_BASE_ADDR;
}

const uint8_t *bootloader_source(void) {
    return (const uint8_t *)(uintptr_t)BOOTLOADER_BASE;
}

uint32_t bootloader_crc32(const uint8_t *data, uint32_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    while (len--) {
        crc ^= *data++;
        for (uint8_t bit = 0; bit < 8u; ++bit) {
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
        }
    }
    return ~crc;
}

static uint8_t bootloader_append(char *out, uint16_t capacity, uint16_t *pos,
                                 const char *text) {
    while (*text) {
        if (*pos + 1u >= capacity) {
            return 0;
        }
        out[(*pos)++] = *text++;
    }
    out[*pos] = 0;
    return 1;
}

static void bootloader_hex(char out[9], uint32_t value) {
    static const char digits[] = "0123456789ABCDEF";
    for (uint8_t i = 0; i < 8u; ++i) {
        out[i] = digits[(value >> ((7u - i) * 4u)) & 15u];
    }
    out[8] = 0;
}

static uint16_t backup_describe(char *out, uint16_t capacity, const char *title,
                                uint32_t start, uint32_t size, uint32_t crc,
                                const char *version, const char *extra) {
    uint16_t pos = 0;
    char hex[9];
    if (!out || !capacity || !version) {
        return 0;
    }
    if (!bootloader_append(out, capacity, &pos, title) ||
        !bootloader_append(out, capacity, &pos, "\r\nBuild target: " HW_TARGET_NAME "\r\nFirmware: ") ||
        !bootloader_append(out, capacity, &pos, version) ||
        !bootloader_append(out, capacity, &pos, "\r\nStart: 0x")) {
        return 0;
    }
    bootloader_hex(hex, start);
    if (!bootloader_append(out, capacity, &pos, hex) ||
        !bootloader_append(out, capacity, &pos, "\r\nSize: 0x")) {
        return 0;
    }
    bootloader_hex(hex, size);
    if (!bootloader_append(out, capacity, &pos, hex) ||
        !bootloader_append(out, capacity, &pos, "\r\nCRC32: ")) {
        return 0;
    }
    bootloader_hex(hex, crc);
    if (!bootloader_append(out, capacity, &pos, hex) ||
        !bootloader_append(out, capacity, &pos, "\r\n") ||
        (extra && !bootloader_append(out, capacity, &pos, extra))) {
        return 0;
    }
    return pos;
}

uint16_t bootloader_describe(char *out, uint16_t capacity, uint32_t crc, const char *version) {
    return backup_describe(out, capacity, "FNIRSI bootloader backup", BOOTLOADER_BASE,
                           BOOTLOADER_SIZE, crc, version, 0);
}

const uint8_t *stock_config_source(void) {
    return (const uint8_t *)(uintptr_t)STOCK_CONFIG_BASE;
}

uint8_t stock_config_signatures(const uint8_t *page) {
    return (uint8_t)((bootloader_word(page) == STOCK_CONFIG_SIGNATURE ? 1u : 0u) |
                     (bootloader_word(page + STOCK_CONFIG_SIGNATURE_END) == STOCK_CONFIG_SIGNATURE ? 2u : 0u));
}

uint16_t stock_config_describe(char *out, uint16_t capacity, uint32_t crc, const char *version,
                               uint8_t signatures) {
    char extra[224];
    uint16_t pos = 0;
    // The page is only meaningful as stock configuration when both signatures
    // are there; the file is written either way, so say which ones were seen.
    // Its layout was only checked against HW4.0 stock firmware 2.1.0.
    if (!bootloader_append(extra, sizeof(extra), &pos, "Signature 0x12345678 at +0x000: ") ||
        !bootloader_append(extra, sizeof(extra), &pos, (signatures & 1u) ? "present\r\n" : "missing\r\n") ||
        !bootloader_append(extra, sizeof(extra), &pos, "Signature 0x12345678 at +0x15C: ") ||
        !bootloader_append(extra, sizeof(extra), &pos, (signatures & 2u) ? "present\r\n" : "missing\r\n") ||
        !bootloader_append(extra, sizeof(extra), &pos,
                           "Verified only on HW4.0 with stock firmware 2.1.0; on other revisions this is a raw copy of unverified meaning.\r\n")) {
        return 0;
    }
    return backup_describe(out, capacity, "FNIRSI stock config backup", STOCK_CONFIG_BASE,
                           STOCK_CONFIG_SIZE, crc, version, extra);
}
