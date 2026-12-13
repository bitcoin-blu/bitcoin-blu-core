# test-blu chain

Add Bitcoin-Blu testnet3 as a selectable chain in the same application that already runs Bitcoin and Blu mainnet. Bitcoin testnet3 stays on `test-btc`. Blu testnet is a new chain type, not a rename of `TESTNET`.

Source of network constants: [bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu) (`README-BLU.md`, `src/kernel/chainparams.cpp` class `CTestNetParams`, setup commit [`4a0b326`](https://github.com/bitcoin-blu/bitcoin-blu/commit/4a0b326)). That project replaces Bitcoin testnet3 with Blu and keeps the `TESTNET` enum. This project keeps both coins, so test-blu needs its own enum value.

Prerequisite: `doc/bitcoin-blu/btc-chain-name.md` (`main-btc` / `test-btc` names) and `doc/bitcoin-blu/main-blu.md` (`MAIN_BLU` / `-blu` / `blu/` pattern).

Blu-testnet4, Blu-signet, and Blu-regtest are **intentionally** out of scope for this project (not planned). Comparison with upstream 28.3.3: `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md`.

## Goal

`-chain=test-blu` (or `-testblu`) starts a node on the live Bitcoin-Blu testnet3 network: Blu test magic, ports, genesis, address prefixes, and seeds. Default chain remains `main-btc`. Bitcoin `-testnet` / `-chain=test-btc` stays unchanged.

## Network parameters

| Parameter | test-blu |
| --- | --- |
| Chain name | `test-blu` |
| P2P port | `18343` |
| RPC port | `18342` |
| Tor onion bind | `18344` |
| Message magic | `0b110a08` |
| Genesis time | `1794589074` (2026-11-13 16:57:54 UTC) |
| Genesis nonce | `1783805895` |
| Genesis bits | `0x1d00ffff` |
| Genesis message | `24/July/2025 Professional wrestling icon Hulk Hogan dies at 71` |
| Genesis pubkey | `0400aa9d31f160177ff3ab079d8da42cebf91ecc621ffc4c29583a78bcc6e318e54efacf04cd696ac8049b6da39010f56cb6e8c6813f6a6d407a418dbeb7b2914d` |
| Genesis hash | `000000006e5b4222eab7cce9ec5e1cb507152fcf65ebc0ffe555e8114aa11480` |
| Merkle root | `57b495ee87db5e2aa6e7fdd746dc98c0eb5901282829679dfc831829fe41297a` |
| Bech32 HRP | `tt` |
| P2PKH / P2SH / WIF | `0x6f` / `0xc4` / `0xef` |
| xpub / xprv | `0x043587CF` / `0x04358394` |
| DNS seed | `dnsseed-test.bitcoin-02.net.` |
| Signed message magic | `Bitcoin-Blu Signed Msg:\n` |
| Wallet coin type | `1h` (test chain; same as Bitcoin testnet / regtest) |

Upstream Blu genesis coinbase uses a BIP34-style height push (`000000`) in `scriptSig`. Reuse the existing `CreateBluGenesisBlock` helper (same message and pubkey as main-blu; only time/nonce/hash differ) so the genesis hash matches the live network.

### Comparison

| Parameter | main-blu | test-blu | Bitcoin `test-btc` |
| --- | --- | --- | --- |
| Magic | `f9beb5da` | `0b110a08` | `0b110907` |
| P2P / RPC | `8343` / `8342` | `18343` / `18342` | `18333` / `18332` |
| Genesis time | `1753427181` | `1794589074` | `1296688602` |
| Genesis hash | `0000000043770b6c…` | `000000006e5b4222…` | `000000000933ea01…` |
| Min-difficulty blocks | no | yes | yes |
| HRP | `bb` | `tt` | `tb` |
| P2PKH / P2SH / WIF | `0x19` / `0x56` / `0xbc` | `0x6f` / `0xc4` / `0xef` | `0x6f` / `0xc4` / `0xef` |
| Checkpoints | yes (main-blu snapshot) | none | Bitcoin’s |
| Min chain work / assumevalid | height-59977 snapshot | zeros (keep) | non-zero |

Merkle root matches main-blu (`57b495ee…297a`): same coinbase script and reward; only time and nonce change the block hash.

### Consensus behavior from upstream Blu testnet

- Subsidy, halvings, PoW timespan/spacing, and `MAX_MONEY` stay Bitcoin-identical.
- `fPowAllowMinDifficultyBlocks = true` (standard testnet 20-minute rule).
- BIP34, BIP65, BIP66, CSV, and Segwit buried activations at height `0`.
- `BIP34Hash` is the test-blu genesis hash.
- Taproot BIP9 deployment `ALWAYS_ACTIVE` from genesis (upstream set this in [`83a4c81`](https://github.com/bitcoin-blu/bitcoin-blu/commit/83a4c81)).
- `MinBIP9WarningHeight = 100000` — **same as main-blu** (temporary until Blu miners stop signalling Taproot bit 2; re-evaluate before that height) so v32 nodes do not permanently warn `Unknown new rules activated (versionbit 2)` ([bitcoin-blu#16](https://github.com/bitcoin-blu/bitcoin-blu/issues/16)). Upstream test-blu left this at `0`; this fork matches main-blu instead.
- `nMinimumChainWork` and `defaultAssumeValid` stay **zero** (no live tip scan for the first PR).
- No checkpoints. No assumeutxo entries (upstream left them commented out).
- Drop the leftover Bitcoin-testnet BIP16 `script_flag_exceptions` entry (`00000000dd30457c…b105`). It is irrelevant on a Blu genesis chain.
- `nPruneAfterHeight = 1000` (same as upstream / Bitcoin testnet3).

## Design choices for this repo

| Topic | Choice |
| --- | --- |
| Enum | Add `ChainType::TESTNET_BLU`. Do not overwrite `ChainType::TESTNET` (`test-btc`). Upstream reused `TESTNET`; this fork cannot. |
| Name string | `"test-blu"` only. No `"test"` alias (already removed for Bitcoin; would also collide with intent). |
| Datadir | `test-blu/` under the data directory. Do **not** reuse Bitcoin’s `testnet3/` (that stays `test-btc`). Upstream stores Blu testnet in `testnet3/`; operators migrating must move data (docs only). |
| Convenience flag | `-testblu` equivalent to `-chain=test-blu` (same mutual-exclusion pattern as `-blu` / `-testnet4`). Do **not** repurpose `-testnet` (that remains Bitcoin `test-btc`). |
| Fixed seeds | Own Blu test seed inputs and compiled array (do not reuse Bitcoin `chainparams_seed_test`). See Seeds below. |
| `nMinimumChainWork` / `defaultAssumeValid` | **Keep zeros** (no tip scan for this feature). |
| `MinBIP9WarningHeight` | **`100000`**, same as main-blu (not upstream test-blu’s `0`). |
| Assumed chain sizes | Do not copy Bitcoin testnet’s multi‑hundred‑GiB guesses or upstream’s leftover `93` / `19`. Start at `1` / `1` GiB (same pattern as main-blu). |
| Qt / product branding | Out of this PR. Tracked in `doc/bitcoin-blu/branding.md`. |
| Kernel C API (`btck_ChainType`) | Defer. Tracked in `doc/bitcoin-blu/branding.md`. |
| Upstream datadir migration | **Docs only** — no automatic relocate. Existing Bitcoin-Blu `-testnet` installs keep data in `testnet3/`; operators must move into `test-blu/`. See Migration below. |
| BIP44 coin type | `1h` via existing `IsTestChain()` path. No SLIP-0044 mainnet coin type on test-blu. |
| `IsTestChain()` | Must be **true** for test-blu. Current allow-list (`MAIN`, `MAIN_BLU` only) already treats every other chain as a test chain — no change required once `TESTNET_BLU` is added. |
| Signed messages | Use Blu magic (`Bitcoin-Blu Signed Msg:\n`) on test-blu as well as main-blu so Blu test signatures do not verify as Bitcoin. Extend `MessageMagicForChain()` beyond `MAIN_BLU` alone. |
| Address decode | HRP `tt` does not collide with Bitcoin `tb` the way `bb` collides with Base58. The global `length != 34` gate already in `DecodeDestination` remains correct and harmless for `tt`. |
| Binaries | Keep one binary family. Select with `-testblu` / `-chain=test-blu`. |
| Scope | **test-blu only.** No Blu-testnet4, Blu-signet, or Blu-regtest in this change. |
| Options plumbing | Reuse `TestNetOptions` / `ReadTestNetArgs` / `ApplyDeploymentOptions` (same as Bitcoin `TESTNET` in this tree). Do not reuse `MainNetOptions`. |
| Headers-sync | Copy the current Bitcoin `CTestNetParams` `HeadersSyncParams` from this tree as the starting point (upstream v28 had no separate struct). |

## Implementation changes

### 1. Chain type and CLI

- `src/util/chaintype.h` / `.cpp`: add `TESTNET_BLU`; map to/from `"test-blu"`.
- `src/chainparamsbase.h`: extend `LIST_CHAIN_NAMES` with `test-blu`.
- `src/chainparamsbase.cpp`: `CreateBaseChainParams` → datadir `test-blu`, RPC `18342`; add `-testblu` help text. Leave `-testnet` → `test-btc` / `testnet3` / `18332` alone.
- `src/common/args.cpp`: accept `-chain=test-blu` and `-testblu`; mutual exclusion with `-blu` / `-testnet` / `-signet` / `-regtest` / `-testnet4` / `-chain`. Recognize config section `[test-blu]`.
- Default chain stays `main-btc`.

### 2. Full chain params

- `src/kernel/chainparams.h` / `.cpp`: new params class (e.g. `CTestBluParams`) and `CChainParams::TestBlu()` factory with the table above.
- Genesis: call existing `CreateBluGenesisBlock(1794589074, 1783805895, 0x1d00ffff, 1, 50 * COIN)` (or equivalent overload). Assert genesis hash and merkle root from the table.
- `src/chainparams.cpp`: `CreateChainParams` / `SelectParams` cases using `TestNetOptions`.
- `GetNetworkForMagic`: map `0b110a08` → `TESTNET_BLU` (distinct from Bitcoin testnet3 `0b110907`).
- Seeds: DNS `dnsseed-test.bitcoin-02.net.` plus Blu fixed-seed array (see Seeds).
- `nPruneAfterHeight = 1000`; `fPowAllowMinDifficultyBlocks = true`; empty checkpoints; no assumeutxo; no BIP16 script exception.
- `MinBIP9WarningHeight = 100000` (same as main-blu).
- Assumed sizes: `m_assumed_blockchain_size = 1`, `m_assumed_chain_state_size = 1`.
- `chainTxData`: leave default / empty (upstream commented out stale Bitcoin data; no tip scan).
- Headers-sync: same struct values as local `CTestNetParams`.

### 3. Wallet and signing

- New test-blu wallets already derive at `/1h` once `IsTestChain()` is true — no special `4353123h` path.
- `src/common/signmessage.cpp`: select `"Bitcoin-Blu Signed Msg:\n"` when chain is `MAIN_BLU` **or** `TESTNET_BLU`.
- External-signer mocks: accept `--chain=test-blu` where chain lists are enumerated.

### 4. Init, tools, docs, migration

- `src/init.cpp`: default-port / assumevalid / minimumchainwork / bind / rpcport help that instantiates test-blu params; do not treat test-blu as deprecated testnet3 (that warning stays on Bitcoin `TESTNET` only).
- `bitcoin-util getchainparams`: emit test-blu fields; add golden JSON under `test/functional/data/util/`.
- User docs: `doc/bitcoin-conf.md`, `doc/files.md`, man pages, `share/examples/bitcoin.conf` — `-testblu`, `-chain=test-blu`, `[test-blu]`, `test-blu/` data path, and migration notes.
- Cross-link from `doc/bitcoin-blu/main-blu.md` that test-blu is specified here.
- Qt placeholders (`networkstyle`, example `tt1…` address) can stay minimal / deferred per `branding.md`.

### 5. What not to change

- Bitcoin `test-btc` consensus, ports, magic, genesis, prefixes, `testnet3/` datadir, and `-testnet` flag.
- Blu `main-blu` params and `-blu`.
- Halving interval, block subsidy schedule, PoW retarget math, and `MAX_MONEY`.
- Bitcoin `testnet4` / `signet` / `regtest`.
- Blu-testnet4 / Blu-signet / Blu-regtest (follow-up; upstream also Blu-ified testnet4 with magic `1c164029` / ports `48343`/`48342` / same genesis+`tt` HRP — network magic is what separates them).
- Qt branding / icons / network style, kernel `btck_ChainType`, and default Application Support product name — see `doc/bitcoin-blu/branding.md`.
- Automatic datadir migration (documentation only).

## Test plan

### Unit

| Area | Where | Cover |
| --- | --- | --- |
| Chain selection | `src/test/argsman_tests.cpp` | `-chain=test-blu`; `-testblu`; reject conflicting network flags |
| Params sanity | extend `src/test/chainparams_blu_tests.cpp` | genesis hash/merkle, magic `0b110a08`, port `18343`, HRP `tt`, base58 prefixes, `IsTestChain()` true, `MinBIP9WarningHeight == 100000` |
| Magic mapping | same | `GetNetworkForMagic(0b110a08)` → `TESTNET_BLU`; still map `0b110907` → `TESTNET` |
| Key I/O | `src/test/data/key_io_valid.json` | vectors with `"chain": "test-blu"` and `tt1…` Bech32 (port/adapt upstream Blu test vectors) |
| Signmessage | existing signmessage / util tests | Blu magic signs/verifies on test-blu; does not verify under Bitcoin magic |
| Wallet coin type | `src/wallet/test/` as needed | new descriptors use `/1h/` on test-blu |
| Pow / versionbits | existing iterators over chain types | include `TESTNET_BLU` where chains are enumerated |

### Functional

| Area | Where | Cover |
| --- | --- | --- |
| `getchainparams` | `getchainparams-test-blu.json` + `bitcoin-util-test.json` | chain, magic, ports, genesis, HRP |

Functional scope for this feature: **`getchainparams` only**. No mining/send smoke, config/datadir, or cross-chain wallet functional coverage in this change (those can follow later; Blu-regtest remains out of scope).

## Live chain snapshot

**Keep zeros** for `nMinimumChainWork`, `defaultAssumeValid`, and `chainTxData`. No tip scan for this feature.

As of the research pass for this doc (2026-12-11):

| Check | Result |
| --- | --- |
| Fixed seed `157.245.20.33:18343` | TCP accept (reachable) |
| DNS `dnsseed-test.bitcoin-02.net` | No A/AAAA from the research environment — treat as unreliable; rely on the fixed seed |

Assumed sizes stay `1` / `1` GiB. A later refresh from a synced `-testblu` node is optional follow-up, not part of this change.

## Seeds

Yes — create Blu’s own test seed pipeline, parallel to main-blu.

1. Add `contrib/seeds/nodes_test_blu.txt` (one `host:18343` per line).
2. Extend `contrib/seeds/generate-seeds.py` (or the Blu wrapper used for main-blu) to emit `chainparams_seed_test_blu[]`.
3. Prefer extending `src/chainparamsseeds_blu.h` (or a sibling header) included only by Blu params, so Bitcoin’s `chainparamsseeds.h` stays untouched.
4. Initial seed list for the first PR:
   - Upstream Blu: `157.245.20.33:18343`
   - Add verified peers from `getnodeaddresses` once a node is synced; drop wrong ports / ephemeral addrs.
5. `CTestBluParams` loads `vFixedSeeds` from `chainparams_seed_test_blu` and keeps `vSeeds` DNS entry `dnsseed-test.bitcoin-02.net.`.

Regenerate when the Blu test peer set grows; the single curated seed above is enough to join the live network for the first PR.

## Migration

Full operator guide: `doc/bitcoin-blu/migrate-28-to-32.1.md`.

Upstream Bitcoin-Blu stores testnet data under `<datadir>/testnet3/` (selected with `-testnet` / `-chain=test-blu`). This app stores:

- Bitcoin `test-btc` → `testnet3/`
- Blu `test-blu` → `test-blu/`

**No automatic migration** in code. Document the manual steps for operators upgrading from Bitcoin-Blu testnet:

1. Stop the old node.
2. Create `<datadir>/test-blu/`.
3. Move Blu test chain files into it: at least `blocks/`, `chainstate/`, `peers.dat`, `banlist.json`, `mempool.dat`, `fee_estimates.dat`, indexes, and Blu test wallets as needed.
4. Keep / adapt config: map old `-testnet` / `[test-blu]` usage on Bitcoin-Blu to `-testblu` or `-chain=test-blu` on this binary. Do not leave Blu chainstate in `testnet3/` — that path is Bitcoin `test-btc` here.
5. Start the new binary with `-testblu` (or `-chain=test-blu`).

## Suggested implementation order

1. `ChainType::TESTNET_BLU` + string + `LIST_CHAIN_NAMES` + `-testblu` + base params (`test-blu/`, RPC `18342`).
2. Full `CTestBluParams` + factories + magic mapping + `MinBIP9WarningHeight = 100000` + Blu test seed header (1 curated peer) + reuse `CreateBluGenesisBlock`.
3. Signmessage: Blu magic for `TESTNET_BLU`.
4. Unit tests for genesis/params/selection/`-testblu` / magic disambiguation vs `test-btc`.
5. Functional: `getchainparams-test-blu.json` golden only.
6. **Manual** migration notes in user docs; cross-link from `main-blu.md`.
7. Branding / kernel C API → later, per `doc/bitcoin-blu/branding.md`.
8. Blu-testnet4 / Blu-regtest → out of scope (separate follow-ups if ever needed).

## Decisions (resolved)

| Topic | Decision |
| --- | --- |
| CLI flag | `-testblu` (≡ `-chain=test-blu`); leave `-testnet` = Bitcoin |
| Datadir subdirectory | `test-blu` (not `testnet3`) |
| Work / assumevalid / `chainTxData` | **keep zeros** (no tip scan) |
| `MinBIP9WarningHeight` | **`100000`** (same as main-blu) |
| Functional tests | **`getchainparams` only** (no mining/send smoke) |
| Blu-testnet4 / Blu-signet / Blu-regtest | **out of scope** |
| Enum | new `TESTNET_BLU` (do not overwrite `TESTNET`) |
| Fixed seeds | own Blu seed file; start with upstream `157.245.20.33:18343` |
| Assumed sizes | GiB fields `1` / `1` |
| Genesis | reuse upstream live-network values (required for peer compatibility) |
| Coin type | `1h` via `IsTestChain()` |
| Signed messages | Blu magic on test-blu |
| BIP16 exception | drop (Bitcoin-testnet leftover) |
| Options / headers-sync | `TestNetOptions`; copy local testnet3 `HeadersSyncParams` |
| Upstream migration | docs only — no automatic relocate |
| Qt / kernel / app datadir name | deferred to `branding.md` |
