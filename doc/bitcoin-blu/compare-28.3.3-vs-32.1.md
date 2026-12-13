# Feature comparison: Bitcoin-Blu 28.3.3 vs bitcoin-blu-core 32.1

Compare the single-coin fork [bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu) at **28.3.3** with this dual-coin tree **bitcoin-blu-core 32.1** (`blu/32.x`).

Upstream 28.3.3 replaces Bitcoin networks with Blu. This project keeps Bitcoin Core v32.1 behaviour for Bitcoin chains and adds Blu as selectable parallel chains.

## At a glance

| Topic | bitcoin-blu **28.3.3** | bitcoin-blu-core **32.1** |
| --- | --- | --- |
| Base | Bitcoin Core ~28.x, Blu-ified | Bitcoin Core **32.1**, dual-coin |
| Product model | One coin (Blu only) | Two coins (Bitcoin **and** Blu) |
| Default chain | Blu mainnet (as `main` / `main-blu`) | Bitcoin `main-btc` |
| Blu mainnet | Yes (replaces Bitcoin main) | Yes (`-blu` / `-chain=main-blu`) |
| Blu testnet3 | Yes (`test-blu`) | Yes (`-testblu` / `-chain=test-blu`) |
| Blu-testnet4 / Blu-signet / Blu-regtest | Present (Blu ports/magic/HRP) | **Intentionally absent** |
| Bitcoin testnet3 / testnet4 / signet / regtest | Replaced or Blu-shifted | Unchanged Bitcoin networks |
| Base Core features (32.x) | Not present (stayed on 28.x) | Full v32.1 feature set |

## Design model

### 28.3.3 — replace Bitcoin with Blu

- Chainparams for each network are Blu’s (new genesis where started, Blu magic/ports/prefixes).
- Operators run a Blu-only binary family (`bitcoinblu-*`).
- Datadir product name is Blu (`~/.bitcoin-blu`, `Application Support/Bitcoin-Blu`).
- Config file renamed to `bitcoinblu.conf`.

### 32.1 — keep Bitcoin, add Blu beside it

- Bitcoin chains remain first-class: `main-btc`, `test-btc`, `testnet4`, `signet`, `regtest`.
- Blu is added as extra `ChainType` values: `MAIN_BLU`, `TESTNET_BLU`.
- One binary family (`bitcoind`, `bitcoin-cli`, …) selects the network with flags / `-chain=`.
- Blu data lives in subdirs under the usual Bitcoin datadir layout: `blu/`, `test-blu/` (not a renamed product datadir by default).

## Networks

| Network | 28.3.3 | 32.1 |
| --- | --- | --- |
| Bitcoin mainnet | Replaced by Blu main | `main-btc` (default) |
| Blu mainnet | Default / only main | `main-blu` via `-blu` |
| Bitcoin testnet3 | Replaced by Blu test | `test-btc` via `-testnet` |
| Blu testnet3 | `test-blu` | `test-blu` via `-testblu` |
| Bitcoin testnet4 | Blu-ified ports/magic/genesis | Stock Bitcoin `testnet4` |
| Blu-testnet4 | Yes (magic `1c164029`, ports `48343`/`48342`, HRP `tt`) | **No — intentional** |
| Bitcoin signet | Blu-shifted ports / HRP `tt` | Stock Bitcoin `signet` |
| Blu-signet | Yes (as Blu-shifted signet) | **No — intentional** |
| Bitcoin regtest | Blu magic/ports / HRP `bbrt` | Stock Bitcoin `regtest` |
| Blu-regtest | Yes | **No — intentional** |

**Decision:** only live Blu networks that matter for this product are **main-blu** and **test-blu**. Blu-testnet4, Blu-signet, and Blu-regtest are out of scope and will not be added.

### Shared Blu network constants (where both implement the chain)

| Parameter | main-blu | test-blu |
| --- | --- | --- |
| P2P / RPC | `8343` / `8342` | `18343` / `18342` |
| Magic | `f9beb5da` | `0b110a08` |
| Bech32 HRP | `bb` | `tt` |
| Genesis hash | `0000000043770b6c…898be6` | `000000006e5b4222…11480` |
| Message magic | `Bitcoin-Blu Signed Msg:\n` | same |
| DNS seed | `dnsseed.bitcoin-02.net.` | `dnsseed-test.bitcoin-02.net.` |

## Consensus / IBD helpers

| Item | 28.3.3 | 32.1 |
| --- | --- | --- |
| Subsidy / halvings / `MAX_MONEY` / PoW spacing | Same as Bitcoin | Same as Bitcoin |
| Taproot on Blu | Active from genesis; BIP9 reporting fixed in 28.3.3 | Active from genesis |
| `MinBIP9WarningHeight` (Blu) | `0` (upstream) | `100000` (intentional; quiet Taproot bit-2 miner signal noise, bitcoin-blu#16) |
| main-blu `assumevalid` / `nMinimumChainWork` / checkpoints | Historically zeros / older snapshots | Height **59977** snapshot (updated in this tree) |
| test-blu `assumevalid` / chainwork / checkpoints | Zeros | Zeros (no tip snapshot yet) |

## Wallet and addresses

| Item | 28.3.3 | 32.1 |
| --- | --- | --- |
| main-blu Base58 / Bech32 prefixes | Blu (`0x19` / `0x56` / `bb`) | Same |
| test-blu prefixes | Test-style + `tt` | Same |
| SLIP-0044 coin type on Blu main | `4353123` (`BBLU`) | Same (`/4353123h` on `MAIN_BLU`) |
| Test-chain coin type | `1h` | `1h` on `test-blu` via `IsTestChain()` |
| `bb` / Base58 length disambiguation (P2A) | Fixed in 28.3.3 (#15) | Present (dual-coin aware) |

## Product / packaging

| Item | 28.3.3 | 32.1 |
| --- | --- | --- |
| Qt app name | `Bitcoin-Blu-Qt` | Still `Bitcoin-Qt` (+ Blu chain entries reuse Bitcoin styles) |
| Icons / branding | Blu icons | Bitcoin Core icons (Blu branding deferred) |
| Default datadir | `Bitcoin-Blu` / `.bitcoin-blu` | Bitcoin-style datadir; Blu under `blu/` / `test-blu/` |
| Config filename | `bitcoinblu.conf` | `bitcoin.conf` |
| Binary names | `bitcoinblu-*` | `bitcoin*` |
| Kernel `btck_ChainType` Blu values | N/A / not dual-coin | Not exposed yet (node `ChainType` only) |

Tracked follow-ups for 32.1 product identity: `doc/bitcoin-blu/branding.md`.

## Protocol / RPC extras

| Item | 28.3.3 | 32.1 |
| --- | --- | --- |
| P2P `askbbluinfo` / `sendbbluinfo` | Yes | No |
| RPC `askbbluinfo` / `listbbluinfo` | Yes | No |
| `-bbluinfo=<str>` | Yes | No |

These are product extras on 28.3.3, not required for joining main-blu / test-blu.

## CLI / chain selection

| Action | 28.3.3 | 32.1 |
| --- | --- | --- |
| Run Blu main | Default (or `main-blu`) | `-blu` or `-chain=main-blu` |
| Run Blu test | `-testnet` / `test-blu` (Blu-only meaning) | `-testblu` or `-chain=test-blu` |
| Run Bitcoin testnet3 | Not available as Bitcoin | `-testnet` / `-chain=test-btc` |
| Mutual exclusion | Single-coin networks | `-blu` / `-testblu` conflict with other network flags |

## Base Core platform (non-Blu)

32.1 includes the full Bitcoin Core **v32.1** change set that 28.3.3 never received (examples: later P2P/validation/wallet/build/CI work landed between 28.x and 32.1). 28.3.3’s Blu product layer sits on an older Core base.

Exact Core delta is upstream Bitcoin history `v28.*` → `v32.1`; this document does not enumerate every Core commit.

## Datadir migration (operators)

| From 28.3.3 | Onto 32.1 |
| --- | --- |
| Blu main in base datadir | Move into `<datadir>/blu/` and start with `-blu` |
| Blu test in `testnet3/` | Move into `<datadir>/test-blu/` and start with `-testblu` |
| Auto-migrate | None — documentation only |

See `doc/bitcoin-blu/migrate-28-to-32.1.md` (operator guide), `doc/bitcoin-blu/main-blu.md`, and `doc/bitcoin-blu/test-blu.md`.

## Summary

| Keep / have in 32.1 | Intentionally not in 32.1 | Deferred / optional vs 28.3.3 |
| --- | --- | --- |
| Dual-coin Bitcoin + Blu | Blu-testnet4 | Qt / icon / app-name branding |
| main-blu + test-blu | Blu-signet | `bitcoinblu-*` binaries / `bitcoinblu.conf` |
| v32.1 Core platform | Blu-regtest | Default `Bitcoin-Blu` datadir product name |
| Updated main-blu assumevalid/checkpoints | Replacing Bitcoin networks | Kernel `btck_ChainType` Blu enums |
| `bbluinfo` P2P/RPC on main-blu (see `bbluinfo.md`) | | |

## Related

- `doc/bitcoin-blu/migrate-28-to-32.1.md` — operator migration 28.x → 32.1
- `doc/bitcoin-blu/main-blu.md` — main-blu specification
- `doc/bitcoin-blu/test-blu.md` — test-blu specification
- `doc/bitcoin-blu/btc-chain-name.md` — `main-btc` / `test-btc` rename
- `doc/bitcoin-blu/branding.md` — product identity follow-ups
- `doc/bitcoin-blu/bbluinfo.md` — port `askbbluinfo` / `sendbbluinfo` / `-bbluinfo`
- Upstream: [bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu) `README-BLU.md`
