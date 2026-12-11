// Copyright (c) 2025-present The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <chainparams.h>
#include <kernel/chainparams.h>
#include <test/util/setup_common.h>
#include <util/chaintype.h>
#include <util/strencodings.h>

#include <boost/test/unit_test.hpp>

BOOST_FIXTURE_TEST_SUITE(chainparams_blu_tests, BasicTestingSetup)

BOOST_AUTO_TEST_CASE(main_blu_params)
{
    const auto params = CreateChainParams(*m_node.args, ChainType::MAIN_BLU);
    const auto& consensus = params->GetConsensus();

    BOOST_CHECK(params->GetChainType() == ChainType::MAIN_BLU);
    BOOST_CHECK_EQUAL(params->GetChainTypeString(), "main-blu");
    BOOST_CHECK(!params->IsTestChain());

    BOOST_CHECK_EQUAL(consensus.hashGenesisBlock.GetHex(),
                      "0000000043770b6cd3992ee9602eaa941d8a5de392c1f1baf1f55eb9cd898be6");
    BOOST_CHECK_EQUAL(params->GenesisBlock().GetHash().GetHex(),
                      "0000000043770b6cd3992ee9602eaa941d8a5de392c1f1baf1f55eb9cd898be6");
    BOOST_CHECK_EQUAL(params->GenesisBlock().hashMerkleRoot.GetHex(),
                      "57b495ee87db5e2aa6e7fdd746dc98c0eb5901282829679dfc831829fe41297a");

    BOOST_CHECK_EQUAL(HexStr(params->MessageStart()), "f9beb5da");
    BOOST_CHECK_EQUAL(params->GetDefaultPort(), 8343);
    BOOST_CHECK_EQUAL(params->Bech32HRP(), "bb");
    // Temporary until Blu miners stop signalling Taproot bit 2; re-evaluate before that height.
    BOOST_CHECK_EQUAL(consensus.MinBIP9WarningHeight, 100000);

    BOOST_CHECK_EQUAL(params->Checkpoints().GetHeight(), 59977);
    BOOST_CHECK_EQUAL(params->Checkpoints().mapCheckpoints.at(59977).GetHex(),
                      "000000000000002ba3f50321a728278256912e7b8cb72e8073e5b25c0ec66bae");

    const auto assumeutxo = params->AssumeutxoForHeight(59977);
    BOOST_REQUIRE(assumeutxo);
    BOOST_CHECK_EQUAL(assumeutxo->blockhash.GetHex(),
                      "000000000000002ba3f50321a728278256912e7b8cb72e8073e5b25c0ec66bae");
    BOOST_CHECK_EQUAL(assumeutxo->hash_serialized.ToString(),
                      "bce3f91e413d273f0919f6bd728973cf0975e7874f24fc9b39200704c7f53af1");
    BOOST_CHECK_EQUAL(assumeutxo->m_chain_tx_count, 109061);

    const auto network = GetNetworkForMagic(params->MessageStart());
    BOOST_REQUIRE(network);
    BOOST_CHECK(*network == ChainType::MAIN_BLU);
}

BOOST_AUTO_TEST_CASE(test_blu_params)
{
    const auto params = CreateChainParams(*m_node.args, ChainType::TESTNET_BLU);
    const auto& consensus = params->GetConsensus();

    BOOST_CHECK(params->GetChainType() == ChainType::TESTNET_BLU);
    BOOST_CHECK_EQUAL(params->GetChainTypeString(), "test-blu");
    BOOST_CHECK(params->IsTestChain());

    BOOST_CHECK_EQUAL(consensus.hashGenesisBlock.GetHex(),
                      "000000006e5b4222eab7cce9ec5e1cb507152fcf65ebc0ffe555e8114aa11480");
    BOOST_CHECK_EQUAL(params->GenesisBlock().GetHash().GetHex(),
                      "000000006e5b4222eab7cce9ec5e1cb507152fcf65ebc0ffe555e8114aa11480");
    BOOST_CHECK_EQUAL(params->GenesisBlock().hashMerkleRoot.GetHex(),
                      "57b495ee87db5e2aa6e7fdd746dc98c0eb5901282829679dfc831829fe41297a");

    BOOST_CHECK_EQUAL(HexStr(params->MessageStart()), "0b110a08");
    BOOST_CHECK_EQUAL(params->GetDefaultPort(), 18343);
    BOOST_CHECK_EQUAL(params->Bech32HRP(), "tt");
    BOOST_CHECK_EQUAL(params->Base58Prefix(CChainParams::PUBKEY_ADDRESS)[0], 111);
    BOOST_CHECK_EQUAL(params->Base58Prefix(CChainParams::SCRIPT_ADDRESS)[0], 196);
    BOOST_CHECK_EQUAL(params->Base58Prefix(CChainParams::SECRET_KEY)[0], 239);
    BOOST_CHECK(consensus.fPowAllowMinDifficultyBlocks);
    // Same as main-blu (temporary Taproot bit-2 warning suppression).
    BOOST_CHECK_EQUAL(consensus.MinBIP9WarningHeight, 100000);
    BOOST_CHECK(consensus.nMinimumChainWork.IsNull());
    BOOST_CHECK(consensus.defaultAssumeValid.IsNull());

    const auto network = GetNetworkForMagic(params->MessageStart());
    BOOST_REQUIRE(network);
    BOOST_CHECK(*network == ChainType::TESTNET_BLU);

    // Distinct from Bitcoin testnet3 magic.
    const auto test_btc = CreateChainParams(*m_node.args, ChainType::TESTNET);
    BOOST_CHECK(HexStr(test_btc->MessageStart()) != HexStr(params->MessageStart()));
    const auto test_btc_network = GetNetworkForMagic(test_btc->MessageStart());
    BOOST_REQUIRE(test_btc_network);
    BOOST_CHECK(*test_btc_network == ChainType::TESTNET);
}

BOOST_AUTO_TEST_SUITE_END()
