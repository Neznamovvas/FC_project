#include "../include/dh/dh_service.h"
#include "../include/service.h"   
#include <random>
#include <stdexcept>

namespace {

BigInt random_in_range(const BigInt& lo, const BigInt& hi) {
    static thread_local std::mt19937_64 gen{std::random_device{}()};
    BigInt range = hi - lo + 1;
    if (range <= 0) return lo;
    BigInt offset = 0, scale = 1;
    BigInt tmp = range;
    while (tmp > 0) {
        offset += BigInt(gen()) * scale;
        scale <<= 64;
        tmp >>= 64;
    }
    return lo + (offset % range);
}

} 

DhKeyPair DhService::generate_keypair() const {
    if (params_.p <= 2)
        throw std::invalid_argument("DhService: invalid p");
    BigInt x = random_in_range(2, params_.p - 2);
    CryptoService svc;
    BigInt y = svc.pow_mod(params_.g, x, params_.p);
    return {x, y};
}

bool DhService::is_valid_public_key(const BigInt& y) const {
    if (y <= 1 || y >= params_.p - 1)
        return false;
    CryptoService svc;
    
    if (svc.pow_mod(y, BigInt(2), params_.p) == 1)
        return false;
    return true;
}

DhSharedSecret DhService::compute_shared_secret(const BigInt& private_key,
                                                const BigInt& peer_public_key) const {
    if (!is_valid_public_key(peer_public_key))
        throw std::invalid_argument("DhService: invalid peer public key");
    CryptoService svc;
    BigInt K = svc.pow_mod(peer_public_key, private_key, params_.p);
    return {K};
}