#pragma once
#include "../bigint_utils.h"
#include "dh_params.h"

struct DhKeyPair {
    BigInt private_key;
    BigInt public_key;
};

struct DhSharedSecret {
    BigInt value;
};

class DhService {
public:
    explicit DhService(const DhParams& params) : params_(params) {}

    DhKeyPair generate_keypair() const;

    DhSharedSecret compute_shared_secret(const BigInt& private_key,
                                         const BigInt& peer_public_key) const;

    bool is_valid_public_key(const BigInt& y) const;

    const DhParams& params() const { return params_; }

private:
    DhParams params_;
};