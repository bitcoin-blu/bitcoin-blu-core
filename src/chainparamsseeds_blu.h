// Copyright (c) The Bitcoin Core / Bitcoin-Blu developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or https://opensource.org/license/mit.

#ifndef BITCOIN_CHAINPARAMSSEEDS_BLU_H
#define BITCOIN_CHAINPARAMSSEEDS_BLU_H
/**
 * Fixed seed nodes for Bitcoin-Blu mainnet (main-blu).
 * Generated from contrib/seeds/nodes_main_blu.txt
 *
 * Each line contains a BIP155 serialized (networkID, addr, port) tuple.
 */
inline constexpr uint8_t chainparams_seed_main_blu[]{
    0x01,0x04,0x8b,0x3b,0xce,0xa2,0x20,0x97,
    0x01,0x04,0xaa,0x40,0xf6,0xe1,0x20,0x97,
    0x01,0x04,0x81,0xd4,0xaa,0xe8,0x20,0x97,
    0x01,0x04,0x8b,0x3b,0x97,0xd8,0x20,0x97,
    0x01,0x04,0x95,0x1c,0xac,0x85,0x20,0x97,
};

/**
 * Fixed seed nodes for Bitcoin-Blu testnet3 (test-blu).
 * Generated from contrib/seeds/nodes_test_blu.txt
 */
inline constexpr uint8_t chainparams_seed_test_blu[]{
    0x01,0x04,0x9d,0xf5,0x14,0x21,0x47,0xa7,
};
#endif // BITCOIN_CHAINPARAMSSEEDS_BLU_H
