# BTC chain name

Bitcoin and Bitcoin-Blu will run in the same application. The chain names `main` and `test` do not say which coin they belong to, so Bitcoin's names gain a `-btc` suffix. Blu chain names (`main-blu`, `-blu`, `blu/` datadir) are specified in `doc/bitcoin-blu/main-blu.md`.

## Names

| Chain | Name now | Name after this feature |
| --- | --- | --- |
| Bitcoin mainnet | `main` | `main-btc` |
| Bitcoin testnet3 | `test` | `test-btc` |

`testnet4`, `signet`, and `regtest` stay as they are.

The names are the strings produced and accepted by `ChainTypeToString` and `ChainTypeFromString` in `src/util/chaintype.cpp`. `main` and `test` are no longer accepted. There is no alias.

## What uses the name

- `-chain=<chain>`. The default is `main-btc`. The allowed list is `main-btc, test-btc, testnet4, signet, regtest`.
- Config sections `[main-btc]` and `[test-btc]`, and the prefixed form (`main-btc.rpcport=...`).
- Help text that currently says the testnet3 flag is equivalent to `-chain=test`. It becomes `-chain=test-btc`.
- Messages and RPC errors that print the chain name, including the assumeutxo snapshot error that reports the snapshot network.

The flags `-testnet`, `-testnet4`, `-signet`, and `-regtest` still select the same chains. Only the name shown for `-testnet` changes.

## What stays

The data directory does not follow the chain name. Mainnet still uses the base data directory. Testnet3 still uses `testnet3/`. `testnet4/`, `signet/`, and `regtest/` stay as they are.

Consensus, ports, magic, genesis, and the on-disk layout are unchanged. Historical release notes are left as written. Uses of the words "main" and "test" that are not this chain name are left alone.

## Docs and tests

Update current documentation that tells a user to pass `-chain=main` or `-chain=test`, or to write a `[main]` or `[test]` section. `doc/bitcoin-conf.md` and `doc/files.md` are the two that state those names. The data-directory table keeps the same paths and shows the new `-chain` values.

Update tests that expect the old strings, including config-section tests and the assumeutxo network-name check. Tests that call `ChainTypeToString` follow the new names on their own. Help-text hashes change if a test compares them.
