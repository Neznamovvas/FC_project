#include "../include/twofish/twofish.h"
#include <stdexcept>
#include <algorithm>

namespace {

inline uint32_t rotl32(uint32_t x, int r) {
    r &= 31;
    if (r == 0) return x;
    return (x << r) | (x >> (32 - r));
}
inline uint32_t rotr32(uint32_t x, int r) {
    r &= 31;
    if (r == 0) return x;
    return (x >> r) | (x << (32 - r));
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

inline void F_function(uint32_t R0, uint32_t R1, int r,
                       const uint32_t K[40],
                       const uint32_t S[4], int k,
                       uint32_t& F0, uint32_t& F1) {
    uint32_t T0 = g_function(R0, S, k);
    uint32_t T1 = g_function(rotl32(R1, 8), S, k);

    uint32_t p0 = (T0 + T1) & 0xFFFFFFFFu;
    uint32_t p1 = (T0 + 2 * T1) & 0xFFFFFFFFu;

    F0 = (p0 + K[2 * r + 8]) & 0xFFFFFFFFu;
    F1 = (p1 + K[2 * r + 9]) & 0xFFFFFFFFu;
}

} 

Twofish::Twofish() {
    keyExpander_ = std::make_shared<TwofishKeyExpander>();
}

void Twofish::setKey(const std::vector<uint8_t>& key) {
    auto rk = keyExpander_->expandKey(key);
    if (rk.size() != 1 || rk[0].size() != 160)
        throw std::logic_error("Twofish: unexpected round key format");

    for (int i = 0; i < 40; ++i)
        K_[i] = loadLE(&rk[0][i * 4]);

    
    for (int i = 0; i < 4; ++i) S_[i] = keyExpander_->getS()[i];
    k_ = keyExpander_->getK();

    keySet_ = true;
}

std::vector<uint8_t>
Twofish::encryptBlockWithKey(const std::vector<uint8_t>& block,
                             const uint32_t K[40],
                             const uint32_t S[4],
                             int k) {
    if (block.size() != 16)
        throw std::invalid_argument("Twofish: block must be 16 bytes");

    uint32_t R0 = loadLE(&block[0]);
    uint32_t R1 = loadLE(&block[4]);
    uint32_t R2 = loadLE(&block[8]);
    uint32_t R3 = loadLE(&block[12]);

    R0 ^= K[0]; R1 ^= K[1]; R2 ^= K[2]; R3 ^= K[3];

    for (int r = 0; r < 16; ++r) {
        uint32_t F0, F1;
        F_function(R0, R1, r, K, S, k, F0, F1);

        uint32_t newR0 = rotr32(R2 ^ F0, 1);
        uint32_t newR1 = rotl32(R3, 1) ^ F1;
        uint32_t newR2 = R0;
        uint32_t newR3 = R1;
        R0 = newR0; R1 = newR1; R2 = newR2; R3 = newR3;
    }

    uint32_t C0 = R2 ^ K[4];
    uint32_t C1 = R3 ^ K[5];
    uint32_t C2 = R0 ^ K[6];
    uint32_t C3 = R1 ^ K[7];

    std::vector<uint8_t> out(16);
    storeLE(&out[0],  C0);
    storeLE(&out[4],  C1);
    storeLE(&out[8],  C2);
    storeLE(&out[12], C3);
    return out;
}

std::vector<uint8_t>
Twofish::decryptBlockWithKey(const std::vector<uint8_t>& block,
                             const uint32_t K[40],
                             const uint32_t S[4],
                             int k) {
    if (block.size() != 16)
        throw std::invalid_argument("Twofish: block must be 16 bytes");

    uint32_t C0 = loadLE(&block[0]);
    uint32_t C1 = loadLE(&block[4]);
    uint32_t C2 = loadLE(&block[8]);
    uint32_t C3 = loadLE(&block[12]);

    
    uint32_t R0i = C2 ^ K[6];
    uint32_t R1i = C3 ^ K[7];
    uint32_t R2i = C0 ^ K[4];
    uint32_t R3i = C1 ^ K[5];
    
    for (int r = 15; r >= 0; --r) {
        uint32_t F0, F1;
        F_function(R0i, R1i, r, K, S, k, F0, F1);
  
        uint32_t prevR2 = rotl32(R0i, 1) ^ F0;
        uint32_t prevR3 = rotr32(R1i ^ F1, 1);
        uint32_t prevR0 = R2i;
        uint32_t prevR1 = R3i;
        R0i = prevR0; R1i = prevR1; R2i = prevR2; R3i = prevR3;
    }

    R0i ^= K[0]; R1i ^= K[1]; R2i ^= K[2]; R3i ^= K[3];

    std::vector<uint8_t> out(16);
    storeLE(&out[0],  R0i);
    storeLE(&out[4],  R1i);
    storeLE(&out[8],  R2i);
    storeLE(&out[12], R3i);
    return out;
}

std::vector<uint8_t>
Twofish::encryptBlock(const std::vector<uint8_t>& block) const {
    if (!keySet_) throw std::logic_error("Twofish: key not set");
    return encryptBlockWithKey(block, K_, S_, k_);
}

std::vector<uint8_t>
Twofish::decryptBlock(const std::vector<uint8_t>& block) const {
    if (!keySet_) throw std::logic_error("Twofish: key not set");
    return decryptBlockWithKey(block, K_, S_, k_);
}