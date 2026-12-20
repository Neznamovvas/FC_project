#include "../include/twofish/twofish_tables.h"
#include <cstdint>

namespace twofish_tables {

static const uint8_t q0_t0[16] = { 8,1,7,13,6,15,3,2,0,11,5,9,14,12,10,4 };
static const uint8_t q0_t1[16] = { 14,12,11,8,1,2,3,5,15,4,10,6,7,0,9,13 };
static const uint8_t q0_t2[16] = { 11,10,5,14,6,13,9,0,12,8,15,3,2,4,7,1 };
static const uint8_t q0_t3[16] = { 13,7,15,4,1,2,6,14,9,11,3,0,8,5,12,10 };

static const uint8_t q1_t0[16] = { 2,8,11,13,15,7,6,14,3,1,9,4,0,10,12,5 };
static const uint8_t q1_t1[16] = { 1,14,2,11,4,12,3,7,6,13,10,5,15,9,0,8 };
static const uint8_t q1_t2[16] = { 4,12,7,5,1,6,9,10,0,14,13,8,2,11,3,15 };
static const uint8_t q1_t3[16] = { 11,9,5,1,12,3,13,14,6,4,7,15,2,0,8,10 };

static inline uint8_t ror4_1(uint8_t v) {
    return (uint8_t)(((v >> 1) | ((v & 1) << 3)) & 0xF);
}

static uint8_t build_q(int x, const uint8_t t0[16], const uint8_t t1[16],
                       const uint8_t t2[16], const uint8_t t3[16]) {
    uint8_t a0 = (uint8_t)((x >> 4) & 0xF);
    uint8_t b0 = (uint8_t)(x & 0xF);

    uint8_t a1 = (uint8_t)(a0 ^ b0);
    uint8_t b1 = (uint8_t)(a0 ^ ror4_1(b0) ^ ((a0 << 3) & 0xF));

    uint8_t a2 = t0[a1];
    uint8_t b2 = t1[b1];

    uint8_t a3 = (uint8_t)(a2 ^ b2);
    uint8_t b3 = (uint8_t)(a2 ^ ror4_1(b2) ^ ((a2 << 3) & 0xF));

    uint8_t a4 = t2[a3];
    uint8_t b4 = t3[b3];

    return (uint8_t)(((b4 << 4) | a4) & 0xFF);
}

static uint8_t q0_storage[256];
static uint8_t q1_storage[256];

static struct QInit {
    QInit() {
        for (int i = 0; i < 256; ++i) {
            q0_storage[i] = build_q(i, q0_t0, q0_t1, q0_t2, q0_t3);
            q1_storage[i] = build_q(i, q1_t0, q1_t1, q1_t2, q1_t3);
        }
    }
} q_init_instance;

const uint8_t* q0 = q0_storage;
const uint8_t* q1 = q1_storage;

const uint8_t MDS[4][4] = {
    { 0x01, 0xEF, 0x5B, 0x5B },
    { 0x5B, 0xEF, 0xEF, 0x01 },
    { 0xEF, 0x5B, 0x01, 0xEF },
    { 0xEF, 0x01, 0xEF, 0x5B }
};

const uint8_t RS[4][8] = {
    { 0x01, 0xA4, 0x55, 0x87, 0x5A, 0x58, 0xDB, 0x9E },
    { 0xA4, 0x56, 0x82, 0xF3, 0x1E, 0xC6, 0x68, 0xE5 },
    { 0x02, 0xA1, 0xFC, 0xC1, 0x47, 0xAE, 0x3D, 0x19 },
    { 0xA4, 0x55, 0x87, 0x5A, 0x58, 0xDB, 0x9E, 0x03 }
};

}