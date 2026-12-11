#!/usr/bin/env python3
# Copyright (c) The Bitcoin-Blu developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or http://www.opensource.org/licenses/mit-license.php.
"""Test bbluinfo P2P/RPC on main-blu."""

from test_framework.messages import msg_askbbluinfo, msg_sendbbluinfo
from test_framework.p2p import P2PInterface
from test_framework.test_framework import BitcoinTestFramework
from test_framework.test_node import ErrorMatch
from test_framework.util import assert_equal


class BbluinfoAskCapture(P2PInterface):
    def __init__(self):
        super().__init__()
        self.got_send = False
        self.last_info = None

    def on_sendbbluinfo(self, message):
        self.got_send = True
        self.last_info = message.info


class BbluinfoTest(BitcoinTestFramework):
    def set_test_params(self):
        self.chain = "blu"
        self.setup_clean_chain = True
        self.num_nodes = 2
        self.uses_wallet = None
        # Override main-blu minimum chain work so two genesis-only nodes stay connected.
        minwork = ["-minimumchainwork=0x00"]
        self.extra_args = [
            minwork + ["-bbluinfo=hello-blu"],
            minwork,
        ]

    def bitcoind_peer_addr(self, node):
        """Addr of the other bitcoind peer as seen by node."""
        for p in node.getpeerinfo():
            # Exclude inbound connections from the python P2P framework (connection_type)
            if p.get("connection_type") in ("outbound-full-relay", "manual", "block-relay-only"):
                return p["addr"]
            if p["addr"].startswith("127.0.0.1:") and not p.get("addrlocal", "").startswith("127.0.0.1:"):
                return p["addr"]
        # Fallback: first 127.0.0.1 peer
        for p in node.getpeerinfo():
            if p["addr"].startswith("127.0.0.1:"):
                return p["addr"]
        raise AssertionError("no bitcoind peer found")

    def run_test(self):
        node_a, node_b = self.nodes
        # setup_network already connected node1 -> node0

        peer_addr = self.bitcoind_peer_addr(node_b)

        self.log.info("askbbluinfo receives configured string")
        node_b.askbbluinfo(peer_addr)
        self.wait_until(
            lambda: any(
                i["addr"] == peer_addr and i["bbluinfo"] == "hello-blu"
                for i in node_b.listbbluinfo()
            )
        )

        self.log.info("unsolicited sendbbluinfo overwrites cache, including to empty")
        sender = node_b.add_p2p_connection(P2PInterface())
        sender.send_and_ping(msg_sendbbluinfo("temp-value"))
        self.wait_until(lambda: any(i["bbluinfo"] == "temp-value" for i in node_b.listbbluinfo()))
        sender.send_and_ping(msg_sendbbluinfo(""))
        self.wait_until(
            lambda: any(
                i["bbluinfo"] == "" and i["addr"] != peer_addr for i in node_b.listbbluinfo()
            )
        )
        node_b.disconnect_p2ps()

        minwork = ["-minimumchainwork=0x00"]

        self.log.info("unset -bbluinfo ignores askbbluinfo")
        self.restart_node(0, extra_args=minwork)
        self.connect_nodes(1, 0)
        asker = node_a.add_p2p_connection(BbluinfoAskCapture())
        asker.send_and_ping(msg_askbbluinfo())
        assert_equal(asker.got_send, False)
        node_a.disconnect_p2ps()

        self.log.info("explicit empty -bbluinfo replies with empty string")
        self.restart_node(0, extra_args=minwork + ["-bbluinfo="])
        asker = node_a.add_p2p_connection(BbluinfoAskCapture())
        asker.send_and_ping(msg_askbbluinfo())
        self.wait_until(lambda: asker.got_send and asker.last_info == "")
        node_a.disconnect_p2ps()

        self.log.info("overlong -bbluinfo fails init")
        self.stop_node(0)
        node_a.assert_start_raises_init_error(
            extra_args=minwork + ["-bbluinfo=" + ("x" * 257)],
            expected_msg="bbluinfo string length \\(257\\) exceeds maximum length \\(256\\)",
            match=ErrorMatch.PARTIAL_REGEX,
        )
        self.start_node(0, extra_args=minwork + ["-bbluinfo=hello-blu"])
        self.connect_nodes(1, 0)


if __name__ == "__main__":
    BbluinfoTest(__file__).main()
