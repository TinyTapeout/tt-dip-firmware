/*
 * Flash.cpp, part of the TinyTapeoutDIP project
 *
 *  Created on: Nov 1, 2026
 *      Author: Pat Deegan
 *  Copyright (C) 2026 Pat Deegan, https://psychogenic.com
 */

#include "includes/TTDIPincludes.h"
#include "includes/platform/Flash.h"
#include "includes/platform/platformConfig.h"


namespace Platform {

#define PAGE_SIZE    64u
#define MAGIC        0x54545354u // 'TTST' TT Settings

// Lock bits per the register check in the example (bit 7 = LOCK, bit 15 = FLOCK)
#define CTLR_LOCK    (1u << 7)
#define CTLR_FLOCK   (1u << 15)

typedef struct {
    uint32_t magic;
    uint32_t seq;
    uint32_t crc;   // covers seq + payload
} RecHdr;

#define REC_BYTES   (sizeof(RecHdr) + sizeof(Settings_t))
#define SLOT_SIZE   (((REC_BYTES) + PAGE_SIZE - 1u) & ~(PAGE_SIZE - 1u))
#define NUM_SLOTS   (TTDIP_CONFIGFLASH_STORE_SIZE / SLOT_SIZE)

_Static_assert(NUM_SLOTS >= 2, "Need at least 2 slots for power-fail safety");
_Static_assert((TTDIP_CONFIGFLASH_STORE_BASE % PAGE_SIZE) == 0, "TTDIP_CONFIGFLASH_STORE_BASE must be page aligned");

// CRC32 (bitwise, small and slow)
static uint32_t crc32_update(uint32_t crc, const void *data, size_t len)
{
    const uint8_t *p = (uint8_t*)data;
    while (len--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ (0xEDB88320u & -(crc & 1u));
    }
    return crc;
}

static uint32_t record_crc(uint32_t seq, const void *payload)
{
    uint32_t c = 0xFFFFFFFFu;
    c = crc32_update(c, &seq, sizeof(seq));
    c = crc32_update(c, payload, sizeof(Settings_t));
    return ~c;
}


// ---- Low-level flash ----------------------------------------------------
static void flash_unlock(void)
{
    FLASH->KEYR     = FLASH_KEY1;
    FLASH->KEYR     = FLASH_KEY2;
    FLASH->MODEKEYR = FLASH_KEY1;
    FLASH->MODEKEYR = FLASH_KEY2;
}

static void flash_lock(void)
{
    FLASH->CTLR = CTLR_LOCK | CTLR_FLOCK;
}

static bool flash_is_unlocked(void)
{
    return (FLASH->CTLR & (CTLR_LOCK | CTLR_FLOCK)) == 0;
}

static void flash_wait(void)
{
    while (FLASH->STATR & FLASH_STATR_BSY);
}

static void flash_erase_page(uint32_t addr)
{
    FLASH->CTLR = CR_PAGE_ER;
    FLASH->ADDR = addr;
    FLASH->CTLR = CR_STRT_Set | CR_PAGE_ER;
    flash_wait();
    FLASH->CTLR = 0;
}
#ifdef FLASH_CTLR_BUF_LOAD
#define FBUFLOAD FLASH_CTLR_BUF_LOAD
#elif defined(FLASH_CTLR_BUFLOAD)
#define FBUFLOAD FLASH_CTLR_BUFLOAD
#else
#define FBUFLOAD 0
#endif
static void flash_program_page(uint32_t addr, const uint32_t *src)
{
    volatile uint32_t *dst = (volatile uint32_t *)addr;

    FLASH->CTLR = CR_PAGE_PG;
    // FLASH->CTLR = CR_BUF_RST | CR_PAGE_PG;
    // CR_BUF_RST not defined for ch32x03x
    FLASH->CTLR = CR_PAGE_PG;
    FLASH->ADDR = addr;
    flash_wait();

    for (unsigned i = 0; i < PAGE_SIZE / 4; i++) {
        dst[i] = src[i];
        FLASH->CTLR = CR_PAGE_PG | FBUFLOAD;
        flash_wait();
    }

    FLASH->CTLR = CR_PAGE_PG | CR_STRT_Set;
    flash_wait();
    FLASH->CTLR = 0;
}

// ---- Slot handling ------------------------------------------------------
static const uint8_t *slot_ptr(unsigned i)
{
    return (const uint8_t *)(TTDIP_CONFIGFLASH_STORE_BASE + i * SLOT_SIZE);
}

static bool slot_valid(unsigned i, uint32_t *seq_out)
{
    const uint8_t *p = slot_ptr(i);
    RecHdr h;
    memcpy(&h, p, sizeof(h));
    if (h.magic != MAGIC) return false;
    if (h.crc != record_crc(h.seq, p + sizeof(RecHdr))) return false;
    if (seq_out) *seq_out = h.seq;
    return true;
}

// Returns true if any valid slot exists; sets *idx and *seq to the newest.
static bool find_latest(unsigned *idx, uint32_t *seq)
{
    bool found = false;
    for (unsigned i = 0; i < NUM_SLOTS; i++) {
        uint32_t s;
        if (slot_valid(i, &s) && (!found || s > *seq)) {
            *idx = i;
            *seq = s;
            found = true;
        }
    }
    return found;
}






Flash::Flash() {
}

bool Flash::loadSettings(Settings_t * into) {

    unsigned idx; uint32_t seq;
    if (!find_latest(&idx, &seq)) return false;
    memcpy(into, slot_ptr(idx) + sizeof(RecHdr), sizeof(Settings_t));
    return true;
}
bool Flash::saveSettings(Settings_t * sets_to_save) {

    unsigned cur = 0; uint32_t seq = 0;
    bool have = find_latest(&cur, &seq);

    unsigned next    = have ? (cur + 1) % NUM_SLOTS : 0;
    uint32_t new_seq = have ? seq + 1 : 1;

    // Build the full slot image in RAM
    uint32_t buf[SLOT_SIZE / 4];
    memset(buf, 0xFF, sizeof(buf));
    RecHdr h = { MAGIC, new_seq, record_crc(new_seq, sets_to_save) };
    memcpy((uint8_t *)buf, &h, sizeof(h));
    memcpy((uint8_t *)buf + sizeof(h), sets_to_save, sizeof(Settings_t));

    uint32_t base = (uint32_t)slot_ptr(next);

    __disable_irq();
    flash_unlock();
    bool ok = flash_is_unlocked();
    if (ok) {
        for (uint32_t off = 0; off < SLOT_SIZE; off += PAGE_SIZE)
            flash_erase_page(base + off);
        for (uint32_t off = 0; off < SLOT_SIZE; off += PAGE_SIZE)
            flash_program_page(base + off, buf + off / 4);
    }
    flash_lock();
    __enable_irq();

    if (!ok) return false;

    // Verify
    uint32_t slt;
    return slot_valid(next, &slt) && slt == new_seq &&
           memcmp(slot_ptr(next) + sizeof(RecHdr), sets_to_save, sizeof(Settings_t)) == 0;
}

} /* namespace Platform */
