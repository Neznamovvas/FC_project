#include "../include/twofish/twofish_key_expander.h"
#include <algorithm>
#include <stdexcept>

namespace {

inline uint32_t rotl32(uint32_t x, int r) {
    r &= 31;
    if (r == 0) return x;
    return (x << r) | (x >> (32 - r));
}

inline uint32_t loadLE(const uint8_t* p) {
    return  uint32_t(p[0])
         | (uint32_t(p[1]) << 8)
         | (uint32_t(p[2]) << 16)
         | (uint32_t(p[3]) << 24);
}
inline void storeLE(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
    p[3] = (uint8_t)((v >> 24) & 0xFF);
}

inline uint8_t gf_mul(uint8_t a, uint8_t b) {
    uint8_t r = 0;
    for (int i = 0; i < 8; ++i) {
        if (b & 1) r ^= a;
        bool hi = (a & 0x80) != 0;
        a <<= 1;
        if (hi) a ^= 0x69;
        b >>= 1;
    }
    return r;
}

inline uint8_t gf_mul_rs(uint8_t a, uint8_t b) {
    uint8_t r = 0;
    for (int i = 0; i < 8; ++i) {
        if (b & 1) r ^= a;
        bool hi = (a & 0x80) != 0;
        a <<= 1;
        if (hi) a ^= 0x4D;
        b >>= 1;
    }
    return r;
}

inline uint32_t mds_mul(const uint8_t in[4]) {
    uint8_t out[4] = {0,0,0,0};
    for (int r = 0; r < 4; ++r) {
        uint8_t acc = 0;
        for (int c = 0; c < 4; ++c)
            acc ^= gf_mul(twofish_tables::MDS[r][c], in[c]);
        out[r] = acc;
    }
    return  uint32_t(out[0])
         | (uint32_t(out[1]) << 8)
         | (uint32_t(out[2]) << 16)
         | (uint32_t(out[3]) << 24);
}

inline uint32_t h_function(uint32_t X, const uint32_t L[4], int k) {
    uint8_t b[4] = {
        (uint8_t)( X        & 0xFF),
        (uint8_t)((X >> 8)  & 0xFF),
        (uint8_t)((X >> 16) & 0xFF),
        (uint8_t)((X >> 24) & 0xFF)
    };

    if (k == 4) {
        b[0] ^= (uint8_t)(L[3] & 0xFF);
        b[1] ^= (uint8_t)((L[3] >> 8) & 0xFF);
        b[2] ^= (uint8_t)((L[3] >> 16) & 0xFF);
        b[3] ^= (uint8_t)((L[3] >> 24) & 0xFF);
        b[0] = twofish_tables::q1[b[0]];
        b[1] = twofish_tables::q0[b[1]];
        b[2] = twofish_tables::q0[b[2]];
        b[3] = twofish_tables::q1[b[3]];
    }
    if (k >= 3) {
        b[0] ^= (uint8_t)(L[2] & 0xFF);
        b[1] ^= (uint8_t)((L[2] >> 8) & 0xFF);
        b[2] ^= (uint8_t)((L[2] >> 16) & 0xFF);
        b[3] ^= (uint8_t)((L[2] >> 24) & 0xFF);
        b[0] = twofish_tables::q1[b[0]];
        b[1] = twofish_tables::q1[b[1]];
        b[2] = twofish_tables::q0[b[2]];
        b[3] = twofish_tables::q0[b[3]];
    }
    b[0] ^= (uint8_t)(L[1] & 0xFF);
    b[1] ^= (uint8_t)((L[1] >> 8) & 0xFF);
    b[2] ^= (uint8_t)((L[1] >> 16) & 0xFF);
    b[3] ^= (uint8_t)((L[1] >> 24) & 0xFF);
    b[0] = twofish_tables::q1[b[0]];
    b[1] = twofish_tables::q0[b[1]];
    b[2] = twofish_tables::q1[b[2]];
    b[3] = twofish_tables::q0[b[3]];

    b[0] ^= (uint8_t)(L[0] & 0xFF);
    b[1] ^= (uint8_t)((L[0] >> 8) & 0xFF);
    b[2] ^= (uint8_t)((L[0] >> 16) & 0xFF);
    b[3] ^= (uint8_t)((L[0] >> 24) & 0xFF);
    b[0] = twofish_tables::q1[b[0]];
    b[1] = twofish_tables::q1[b[1]];
    b[2] = twofish_tables::q0[b[2]];
    b[3] = twofish_tables::q1[b[3]];

    return  uint32_t(b[0])
         | (uint32_t(b[1]) << 8)
         | (uint32_t(b[2]) << 16)
         | (uint32_t(b[3]) << 24);
}

inline uint32_t g_function(uint32_t X, const uint32_t S[4], int k) {
    uint32_t h = h_function(X, S, k);
    uint8_t b[4] = {
        (uint8_t)( h        & 0xFF),
        (uint8_t)((h >> 8)  & 0xFF),
        (uint8_t)((h >> 16) & 0xFF),
        (uint8_t)((h >> 24) & 0xFF)
    };
    return mds_mul(b);
}

}

std::vector<std::vector<uint8_t>>
TwofishKeyExpander::expandKey(const std::vector<uint8_t>& key) const {
    if (key.size() != 16 && key.size() != 24 && key.size() != 32)
        throw std::invalid_argument("TwofishKeyExpander: key must be 16/24/32 bytes");

    k_ = (int)(key.size() / 8);

    uint32_t M[8] = {0};
    for (int i = 0; i < 2 * k_; ++i)
        M[i] = loadLE(&key[i * 4]);

    for (int i = 0; i < k_; ++i) {
        uint8_t in[8];
        storeLE(&in[0], M[2 * i]);
        storeLE(&in[4], M[2 * i + 1]);

        uint8_t out4[4] = {0,0,0,0};
        for (int r = 0; r < 4; ++r) {
            uint8_t acc = 0;
            for (int c = 0; c < 4; ++c) {
                acc ^= gf_mul_rs(twofish_tables::RS[r][c], in[c]);
                acc ^= gf_mul_rs(twofish_tables::RS[r][c + 4], in[c + 4]);
            }
            out4[r] = acc;
        }
        S_[i] = loadLE(out4);
    }

    uint32_t K[40] = {0};
    const uint32_t rho = 0x01010101u;

    for (int i = 0; i < 20; ++i) {
        uint32_t A = h_function(uint32_t(2 * i) * rho, S_, k_);
        uint32_t B = rotl32(h_function(uint32_t(2 * i + 1) * rho, S_, k_), 8);
        K[2 * i]     = (A + B) & 0xFFFFFFFFu;
        K[2 * i + 1] = rotl32((A + 2 * B) & 0xFFFFFFFFu, 9);
    }

    std::vector<uint8_t> out(160);
    for (int i = 0; i < 40; ++i)
        storeLE(&out[i * 4], K[i]);

    return {out};
}