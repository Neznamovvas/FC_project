#include "../include/mars/mars.h"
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


inline uint32_t S0(uint32_t x) { return mars_tables::S[x & 0xFFu]; }
inline uint32_t S1(uint32_t x) { return mars_tables::S[256u + (x & 0xFFu)]; }
inline uint32_t Sbox(uint32_t x) { return mars_tables::S[x & 0x1FFu]; }

} 

Mars::Mars() {
    keyExpander_ = std::make_shared<MarsKeyExpander>();
}

void Mars::setKey(const std::vector<uint8_t>& key) {
    auto rk = keyExpander_->expandKey(key);
    if (rk.size() != 1 || rk[0].size() != 160)
        throw std::logic_error("Mars: unexpected round key format");
    for (int i = 0; i < 40; ++i)
        K_[i] = loadLE(&rk[0][i * 4]);
    keySet_ = true;
}

std::vector<uint8_t>
Mars::encryptBlockWithKey(const std::vector<uint8_t>& block,
                          const uint32_t K[40]) {
    if (block.size() != 16)
        throw std::invalid_argument("Mars: block must be 16 bytes");

    uint32_t A = loadLE(&block[0]);
    uint32_t B = loadLE(&block[4]);
    uint32_t C = loadLE(&block[8]);
    uint32_t D = loadLE(&block[12]);

    
    A += K[0]; B += K[1]; C += K[2]; D += K[3];

    for (int i = 0; i < 8; ++i) {
        uint32_t sA = Sbox(A);
        B = (B ^ sA) + S1(A >> 8);
        C = C + S0(A >> 16);
        D = D ^ S1(A >> 24);

        uint32_t newA = rotr32(A, 24);
        if (i == 1 || i == 5) newA += B;
        if (i == 0 || i == 4) newA += D;

        
        uint32_t tmp = A;
        A = B; B = C; C = D; D = newA;
        (void)tmp;
    }
    
    for (int i = 0; i < 16; ++i) {
              
        uint32_t R = rotl32(A, 13);
        R = R * K[2 * i + 5];
        R = rotl32(R, 10);
   
        uint32_t M = A + K[2 * i + 4];
        M = rotl32(M, (int)((R >> 5) & 31u));
        
        uint32_t L = Sbox(M) ^ (R >> 5) ^ R;
        L = rotl32(L, (int)(R & 31u));
        
        if (i < 8) {
            B = B + L;
            C = C + M;
            D = D ^ R;
        } else {
            B = B ^ R;
            C = C + M;
            D = D + L;
        }
        
        uint32_t newA = rotl32(A, 13);
        A = B; B = C; C = D; D = newA;
    }

    
    for (int i = 0; i < 8; ++i) {
        if (i == 3 || i == 7) A = A - B;
        if (i == 2 || i == 6) A = A - D;

        B = B ^ S1(A);
        C = C - S0(rotl32(A, 8));
        D = (D - S1(rotl32(A, 16))) ^ S0(rotl32(A, 24));

        
        uint32_t newA = rotl32(A, 24);
        A = B; B = C; C = D; D = newA;
    }

    A -= K[36]; B -= K[37]; C -= K[38]; D -= K[39];

    std::vector<uint8_t> out(16);
    storeLE(&out[0],  A);
    storeLE(&out[4],  B);
    storeLE(&out[8],  C);
    storeLE(&out[12], D);
    return out;
}

std::vector<uint8_t>
Mars::encryptBlock(const std::vector<uint8_t>& block) const {
    if (!keySet_) throw std::logic_error("Mars: key not set");
    return encryptBlockWithKey(block, K_);
}

std::vector<uint8_t>
Mars::decryptBlock(const std::vector<uint8_t>& block) const {
    if (!keySet_) throw std::logic_error("Mars: key not set");
    if (block.size() != 16)
        throw std::invalid_argument("Mars: block must be 16 bytes");

    uint32_t A = loadLE(&block[0]);
    uint32_t B = loadLE(&block[4]);
    uint32_t C = loadLE(&block[8]);
    uint32_t D = loadLE(&block[12]);

    
    A += K_[36]; B += K_[37]; C += K_[38]; D += K_[39];

    
    for (int i = 7; i >= 0; --i) {
        
        
        
        
        
        uint32_t prevA = rotr32(D, 24);
        uint32_t prevB = A;
        uint32_t prevC = B;
        uint32_t prevD = C;
        A = prevA; B = prevB; C = prevC; D = prevD;

        
        D = (D ^ S0(rotl32(A, 24))) + S1(rotl32(A, 16));
        C = C + S0(rotl32(A, 8));
        B = B ^ S1(A);

        if (i == 2 || i == 6) A = A + D;
        if (i == 3 || i == 7) A = A + B;
    }

    
    for (int i = 15; i >= 0; --i) {
        
        uint32_t prevA = rotr32(D, 13);
        uint32_t prevB = A;
        uint32_t prevC = B;
        uint32_t prevD = C;
        A = prevA; B = prevB; C = prevC; D = prevD;

        
        uint32_t R = rotl32(A, 13);
        R = R * K_[2 * i + 5];
        R = rotl32(R, 10);

        uint32_t M = A + K_[2 * i + 4];
        M = rotl32(M, (int)((R >> 5) & 31u));

        uint32_t L = Sbox(M) ^ (R >> 5) ^ R;
        L = rotl32(L, (int)(R & 31u));

        if (i < 8) {
            D = D ^ R;
            C = C - M;
            B = B - L;
        } else {
            D = D - L;
            C = C - M;
            B = B ^ R;
        }
    }

    for (int i = 7; i >= 0; --i) {
         
        uint32_t curA = D;    
        uint32_t curB = A;    
        uint32_t curC = B;    
        uint32_t curD = C;    
        A = curA; B = curB; C = curC; D = curD;

        if (i == 0 || i == 4) A = A - D;
        if (i == 1 || i == 5) A = A - B;
        A = rotl32(A, 24);

        D = D ^ S1(A >> 24);
        C = C - S0(A >> 16);
        B = (B - S1(A >> 8)) ^ Sbox(A);
    }

    A -= K_[0]; B -= K_[1]; C -= K_[2]; D -= K_[3];

    std::vector<uint8_t> out(16);
    storeLE(&out[0],  A);
    storeLE(&out[4],  B);
    storeLE(&out[8],  C);
    storeLE(&out[12], D);
    return out;
}