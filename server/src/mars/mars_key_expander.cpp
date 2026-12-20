#include "../include/mars/mars_key_expander.h"
#include <algorithm>
#include <stdexcept>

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

} 

std::vector<std::vector<uint8_t>>
MarsKeyExpander::expandKey(const std::vector<uint8_t>& key) const {
    if (key.size() % 4 != 0)
        throw std::invalid_argument("MarsKeyExpander: key must be multiple of 4 bytes");
    size_t n = key.size() / 4;
    if (n < 4 || n > 14)
        throw std::invalid_argument("MarsKeyExpander: key must be 128..448 bits (4..14 words)");

    
    uint32_t T[15] = {0};
    for (size_t i = 0; i < n; ++i)
        T[i] = loadLE(&key[i * 4]);
    T[n] = (uint32_t)n;

    uint32_t K[40] = {0};

    
    for (int j = 0; j < 4; ++j) {
        
        for (int i = 0; i < 15; ++i) {
            uint32_t idx7  = (i + 15 - 7) % 15;
            uint32_t idx2  = (i + 15 - 2) % 15;
            uint32_t val   = T[i]
                           ^ rotl32(T[idx7] ^ T[idx2], 3)
                           ^ uint32_t(4 * i + j);
            T[i] = val;
        }
        
        for (int round = 0; round < 4; ++round) {
            for (int i = 0; i < 15; ++i) {
                uint32_t prev = T[(i + 15 - 1) % 15];
                uint32_t sVal = mars_tables::S[prev & 511u];
                T[i] = rotl32(T[i] + sVal, 9);
            }
        }
        
        for (int i = 0; i < 10; ++i) {
            K[10 * j + i] = T[(4 * i) % 15];
        }
    }

    
    for (int i = 5; i <= 35; i += 2) {
        int j = (int)(K[i] & 3u);          
        uint32_t w = K[i] | 3u;            
        
        
        uint32_t M = 0;
        for (int bit = 2; bit <= 30; ++bit) {
            uint32_t center = (w >> bit) & 1u;
            bool ok = true;
            
            for (int d = -5; d <= 5; ++d) {
                int b = bit + d;
                if (b < 0 || b > 31) { ok = false; break; }
                if (((w >> b) & 1u) != center) { ok = false; break; }
            }
            if (ok) {
                
                uint32_t left  = (w >> (bit - 1)) & 1u;
                uint32_t right = (w >> (bit + 1)) & 1u;
                if (left == center && right == center)
                    M |= (1u << bit);
            }
        }
        int r = (int)(K[i - 1] & 31u);     
        uint32_t p = rotl32(mars_tables::B_CONST[j], r);
        K[i] = w ^ (p & M);
    }
    
    std::vector<uint8_t> out(160);
    for (int i = 0; i < 40; ++i)
        storeLE(&out[i * 4], K[i]);

    return {out};
}