#!/usr/bin/env python3
# Copyright (c) The Bitcoin-Blu developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or http://www.opensource.org/licenses/mit-license.php.
"""Init-time validation for -bbluinfo (main-blu only)."""

from test_framework.test_framework import BitcoinTestFramework
from test_framework.test_node import ErrorMatch


class BbluinfoInitTest(BitcoinTestFramework):
    def set_test_params(self):
        self.num_nodes = 1
        self.setup_clean_chain = True
        self.uses_wallet = None

    def setup_network(self):
        self.add_nodes(self.num_nodes, self.extra_args)
        self.nodes[0].assert_start_raises_init_error(
            extra_args=["-bbluinfo=hello"],
            expected_msg="bbluinfo is only available with -blu",
            match=ErrorMatch.PARTIAL_REGEX,
        )

    def run_test(self):
        pass


if __name__ == "__main__":
    BbluinfoInitTest(__file__).main()
