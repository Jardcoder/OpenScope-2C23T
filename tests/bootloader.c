#include "../src/hw.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t slib_status;
static uint32_t slib_range;
static uint32_t *test_reg(uint32_t addr) {
    assert(addr == FLASH_R_BASE + 0xCCu || addr == FLASH_R_BASE + 0xD0u);
    return addr == FLASH_R_BASE + 0xCCu ? &slib_status : &slib_range;
}
#undef REG32
#define REG32(addr) (*test_reg(addr))
#include "../src/bootloader.c"

static void put_word(uint8_t *dst, uint32_t word) {
    for (uint8_t i = 0; i < 4; ++i) dst[i] = (uint8_t)(word >> (i * 8u));
}

int main(void) {
    uint8_t vectors[8];
    char info[384]; // same size as the buffer in usb_msc_export_stock_config
    assert(BOOTLOADER_SIZE == (HW_TARGET_HW40 ? 28672u : 32768u));
    assert((uintptr_t)bootloader_source() == 0x08000000u);
    assert(bootloader_crc32((const uint8_t *)"123456789", 9) == 0xCBF43926u);
    assert(bootloader_crc32((const uint8_t *)"", 0) == 0);
    slib_status = 0;
    assert(bootloader_readable());
    slib_status = 1u << 3;
    slib_range = 63u | (2u << 22);
    assert(!bootloader_readable());
    slib_range = 2u | (15u << 22);
    assert(!bootloader_readable());
    slib_range = (BOOTLOADER_SIZE / 2048u) | (63u << 22);
    assert(bootloader_readable());
    put_word(vectors, 0x20036078u);
    put_word(vectors + 4, 0x08000101u);
    assert(bootloader_vectors_valid(vectors));
    put_word(vectors + 4, APP_BASE_ADDR | 1u);
    assert(!bootloader_vectors_valid(vectors));
    uint16_t len = bootloader_describe(info, sizeof(info), 0xCBF43926u, "v2026.10.1");
    assert(len == strlen(info) && len < sizeof(info));
    assert(strstr(info, "Build target: " HW_TARGET_NAME "\r\n"));
    assert(strstr(info, "Firmware: v2026.10.1\r\n"));
    assert(strstr(info, "CRC32: CBF43926\r\n"));
    assert(strstr(info, HW_TARGET_HW40 ? "Size: 0x00007000" : "Size: 0x00008000"));
    // The stock configuration page is described the same way, plus its signatures.
    assert((uintptr_t)stock_config_source() == 0x080FF000u && STOCK_CONFIG_SIZE == 0x800u);
    {
        uint8_t page[STOCK_CONFIG_SIZE] = {0};
        assert(stock_config_signatures(page) == 0);
        put_word(page, STOCK_CONFIG_SIGNATURE);
        assert(stock_config_signatures(page) == 1);
        put_word(page + STOCK_CONFIG_SIGNATURE_END, STOCK_CONFIG_SIGNATURE);
        assert(stock_config_signatures(page) == 3);
        put_word(page, 0);
        assert(stock_config_signatures(page) == 2);
    }
    len = stock_config_describe(info, sizeof(info), 0xCBF43926u, "v2026.10.1", 3);
    assert(len == strlen(info) && len < sizeof(info));
    assert(!strncmp(info, "FNIRSI stock config backup\r\n", 28));
    assert(strstr(info, "Build target: " HW_TARGET_NAME "\r\n"));
    assert(strstr(info, "Firmware: v2026.10.1\r\n"));
    assert(strstr(info, "Start: 0x080FF000\r\nSize: 0x00000800\r\n"));
    assert(strstr(info, "CRC32: CBF43926\r\n"));
    assert(strstr(info, "Signature 0x12345678 at +0x000: present\r\n"));
    assert(strstr(info, "Signature 0x12345678 at +0x15C: present\r\n"));
    assert(strstr(info, "Verified only on HW4.0 with stock firmware 2.1.0;"));
    assert(strstr(info, "unverified meaning.\r\n"));
    // Leaves room in the 384-byte buffer of usb_msc_export_stock_config for a longer version string.
    assert(len + 32u < 384u);
    len = stock_config_describe(info, sizeof(info), 0, "v", 2);
    assert(strstr(info, "at +0x000: missing\r\n") && strstr(info, "at +0x15C: present\r\n"));
    len = stock_config_describe(info, sizeof(info), 0, "v", 1);
    assert(strstr(info, "at +0x000: present\r\n") && strstr(info, "at +0x15C: missing\r\n"));
    len = stock_config_describe(info, sizeof(info), 0, "v", 0);
    assert(strstr(info, "at +0x000: missing\r\n") && strstr(info, "at +0x15C: missing\r\n"));
    assert(!stock_config_describe(info, 8, 0, "version", 3));
    assert(!stock_config_describe(info, 150, 0, "version", 3));
    assert(!bootloader_describe(info, 0, 0, "version"));
    assert(!bootloader_describe(info, 8, 0, "version"));
    put_word(vectors + 4, 0x08000100u);
    assert(!bootloader_vectors_valid(vectors));
    put_word(vectors + 4, 0x08000101u);
    put_word(vectors, 0xFFFFFFFFu);
    assert(!bootloader_vectors_valid(vectors));
    put_word(vectors, 0x20000002u);
    assert(!bootloader_vectors_valid(vectors));
    puts("bootloader read-only checks passed (" HW_TARGET_NAME ")");
}
