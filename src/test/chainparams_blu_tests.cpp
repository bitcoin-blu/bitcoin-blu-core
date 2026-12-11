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

    const auto network = GetNetworkForMagic(params->MessageStart());
    BOOST_REQUIRE(network);
    BOOST_CHECK(*network == ChainType::MAIN_BLU);
}

BOOST_AUTO_TEST_SUITE_END()
