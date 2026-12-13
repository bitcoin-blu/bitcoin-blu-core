# main-blu chain

Add Bitcoin-Blu mainnet as a selectable chain in the same application that already runs Bitcoin. Bitcoin stays on `main-btc`. Blu is a new chain type, not a rename of `MAIN`.

Source of network constants: [bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu) (`README-BLU.md`, `src/kernel/chainparams.cpp`). That project replaces Bitcoin main with Blu. This project keeps both.

Prerequisite: `doc/bitcoin-blu/btc-chain-name.md` (`main-btc` / `test-btc` names).

`test-blu` is specified in `doc/bitcoin-blu/test-blu.md`. Blu-testnet4, Blu-signet, and Blu-regtest are intentionally out of scope (see `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md`).

## Goal

`-chain=main-blu` starts a node on the live Bitcoin-Blu mainnet: Blu magic, ports, genesis, address prefixes, and seeds. Default chain remains `main-btc`.

## Network parameters

| Parameter | main-blu |
| --- | --- |
| Chain name | `main-blu` |
| P2P port | `8343` |
| RPC port | `8342` |
| Tor onion bind | `8344` |
| Message magic | `f9beb5da` |
| Genesis time | `1753427181` (2025-07-25 07:06:21 UTC) |
| Genesis nonce | `99411666` |
| Genesis bits | `0x1d00ffff` |
| Genesis message | `24/July/2025 Professional wrestling icon Hulk Hogan dies at 71` |
| Genesis pubkey | `0400aa9d31f160177ff3ab079d8da42cebf91ecc621ffc4c29583a78bcc6e318e54efacf04cd696ac8049b6da39010f56cb6e8c6813f6a6d407a418dbeb7b2914d` |
| Genesis hash | `0000000043770b6cd3992ee9602eaa941d8a5de392c1f1baf1f55eb9cd898be6` |
| Merkle root | `57b495ee87db5e2aa6e7fdd746dc98c0eb5901282829679dfc831829fe41297a` |
| Bech32 HRP | `bb` |
| P2PKH / P2SH / WIF | `0x19` / `0x56` / `0xbc` |
| xpub / xprv | `0x0488B31F` / `0x0488AFE5` |
| DNS seed | `dnsseed.bitcoin-02.net.` |
| Signed message magic | `Bitcoin-Blu Signed Msg:\n` |
| SLIP-0044 coin type | `4353123` (`0x426c63`) |

Upstream Blu genesis coinbase uses a BIP34-style height push (`000000`) in `scriptSig`. Replicate that encoding so the genesis hash matches.

### Consensus behavior from upstream Blu main

- Subsidy, halvings, PoW timespan/spacing, and `MAX_MONEY` stay Bitcoin-identical.
- BIP34, BIP65, BIP66, CSV, and Segwit buried activations at height `0`.
- Taproot BIP9 deployment `ALWAYS_ACTIVE` from genesis.
- `MinBIP9WarningHeight = 100000` (temporary until Blu miners stop signalling Taproot bit 2; re-evaluate before that height) so v32 nodes do not permanently warn `Unknown new rules activated (versionbit 2)` ([bitcoin-blu#16](https://github.com/bitcoin-blu/bitcoin-blu/issues/16)).
- `nMinimumChainWork` and `defaultAssumeValid` use the Live chain snapshot values (height `59977`), not zero.
- Checkpoints at Blu heights `11111`, `33333`, `48500` (hashes from upstream) plus `59977`.
- Assumeutxo snapshot at height `59977` (hash from local `dumptxoutset`).
- No BIP16 / Taproot script-flag exceptions from Bitcoin history.

## Design choices for this repo

| Topic | Choice |
| --- | --- |
| Enum | Add `ChainType::MAIN_BLU`. Do not overwrite `ChainType::MAIN`. |
| Name string | `"main-blu"` only. No `"main"` alias (that would collide with the removed Bitcoin name). |
| Datadir | `blu/` under the data directory. Do not reuse Bitcoin’s empty base datadir. |
| Convenience flag | `-blu` equivalent to `-chain=main-blu` (same mutual-exclusion pattern as `-testnet4`). |
| Fixed seeds | Own Blu seed inputs and compiled array (do not reuse Bitcoin `chainparams_seed_main`). See Seeds below. |
| `nMinimumChainWork` / `defaultAssumeValid` | Set from a synced local Blu node (refreshed 2026-12-11 to height `59977`). See Live chain snapshot below. |
| Qt / product branding | Out of this PR. Tracked in `doc/bitcoin-blu/branding.md`. |
| Default app datadir name | Out of this PR (whether `Bitcoin` vs `Bitcoin-Blu` Application Support). Tracked in `doc/bitcoin-blu/branding.md`. |
| Kernel C API (`btck_ChainType`) | Defer. Tracked in `doc/bitcoin-blu/branding.md`. |
| Upstream datadir migration | **Docs only** — no automatic relocate. Existing Bitcoin-Blu installs keep chain data in the base datadir; operators must move into `blu/`. See Migration below. |
| BIP44 / SLIP-0044 | Support **both** legacy `0h` (upstream Blu wallets) and registered `4353123h` for new descriptors. Default new wallets to `4353123h`; still accept/import `0h` paths. |
| `IsTestChain()` | Must be false for main-blu. Change to an allow-list of production chains (`MAIN`, `MAIN_BLU`); everything else remains a test chain. |
| Signed messages | Message magic must be chain-dependent so Bitcoin and Blu signatures do not verify across coins. |
| Address decode (`bb` HRP) | Port Blu’s Base58/Bech32 disambiguation in `DecodeDestination` (upstream commits `7b7de4757fb6` → `56bb917ff7ae`). See Address decoding below. |
| Binaries | Keep one binary family. Select Blu with `-blu` / `-chain=main-blu`. Do not rename to `bitcoinblu-*` for this feature. |
| Scope | **main-blu only.** No `test-blu`, no Blu-regtest in this change. Functional mining/send smokes wait for a later Blu test chain. |

## Implementation changes

### 1. Chain type and CLI

- `src/util/chaintype.h` / `.cpp`: add `MAIN_BLU`; map to/from `"main-blu"`.
- `src/chainparamsbase.h`: extend `LIST_CHAIN_NAMES`.
- `src/chainparamsbase.cpp`: `CreateBaseChainParams` → datadir `blu`, RPC `8342`; add `-blu` help text.
- `src/common/args.cpp`: accept `-chain=main-blu` and `-blu`; mutual exclusion with `-testnet` / `-signet` / `-regtest` / `-testnet4`.
- Default chain stays `main-btc`.

### 2. Full chain params

- `src/kernel/chainparams.h` / `.cpp`: new params class (e.g. `CMainBluParams`) and `CChainParams::MainBlu()` factory with the table above plus Live chain snapshot values.
- `src/chainparams.cpp`: `CreateChainParams` / `SelectParams` cases.
- `GetNetworkForMagic`: map `f9beb5da` → `MAIN_BLU`.
- Genesis helper: Blu timestamp, pubkey, and BIP34-style coinbase encoding for Blu genesis only (Bitcoin genesis encoding stays unchanged).
- Seeds: DNS seed `dnsseed.bitcoin-02.net.` plus Blu fixed-seed array (see Seeds).
- Fix `IsTestChain()` via allow-list (`MAIN`, `MAIN_BLU`).
- `nPruneAfterHeight = 100000` (same as upstream Blu main / Bitcoin main).
- Headers-sync params: use the same production mainnet-style `HeadersSyncParams` as Bitcoin `CMainParams` in this tree (upstream Blu v28 had no separate headers-sync struct).
- Assumed chain sizes: measured 2026-12-10 ≈ 66 MiB blocks / ≈ 2 MiB chainstate. Use **about 2× today** → guide operators with ~132 MiB / ~4 MiB; set integer GiB fields `m_assumed_blockchain_size = 1` and `m_assumed_chain_state_size = 1` (covers 2× today; not Bitcoin mainnet’s multi‑hundred‑GiB guesses).
- `chainTxData`: fill from scanned `getchaintxstats 4096` (see Live chain snapshot).
- `m_assumeutxo_data`: height `59977` entry from local `dumptxoutset` (see Live chain snapshot).

### 3. Wallet and signing

- `src/wallet/walletutil.cpp`: new main-blu wallets use coin type `4353123h`.
- Keep accepting descriptors / imports that still use legacy Blu `0h` (same as upstream wallets).
- External-signer mocks: accept both `…/0h/…` and `…/4353123h/…` when chain is main-blu.
- `src/common/signmessage.cpp`: select `"Bitcoin-Blu Signed Msg:\n"` on main-blu; keep Bitcoin magic on Bitcoin chains.

### 4. Address decoding (`bb` HRP collision)

Bring over the upstream Blu fix for `DecodeDestination` in `src/key_io.cpp`. Required once main-blu uses Bech32 HRP `bb` and P2PKH version `0x19` (addresses that can encode as `B…` / `BB…`).

Upstream history ([bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu)):

| Commit | Summary |
| --- | --- |
| [`7b7de4757fb617f3237163ce4cec136616b95d0f`](https://github.com/bitcoin-blu/bitcoin-blu/commit/7b7de4757fb617f3237163ce4cec136616b95d0f) | Prefix alone is not enough: legacy Base58 can also start with `BB` / `BB1`. First rule: treat as Bech32 only if HRP matches **and** `str.length() > 35`. |
| [`56bb917ff7ae80e36f2836e664e6afea3a1816f1`](https://github.com/bitcoin-blu/bitcoin-blu/commit/56bb917ff7ae80e36f2836e664e6afea3a1816f1) | Refine the length gate so pay-to-anchor (14 chars) is accepted as Bech32. Final rule: HRP matches **and** `str.length() != 34`. Fixes [issue #15](https://github.com/bitcoin-blu/bitcoin-blu/issues/15). |

**Implement the final `56bb917` rule**, not the intermediate `> 35` check:

```cpp
// The "bb" HRP collides with some mainnet P2PKH addresses (version 0x19).
// Those addresses are always 34 characters and can start with "BB", so the
// prefix alone cannot separate them from Bech32. Every standard Bech32
// address has another length, including the 14-character pay-to-anchor
// address. A 15-byte witness program also encodes to 34 characters on bb
// and tt and stays on the Base58 path; no standard address has that length.
bool is_bech32 = (ToLower(str.substr(0, params.Bech32HRP().size())) == params.Bech32HRP())
    && (str.length() != 34);
```

Behavior to preserve:

| Input | Path | Reason |
| --- | --- | --- |
| `bb1q…` / `BB1Q…` (typical segwit lengths) | Bech32 | HRP match, length ≠ 34 |
| `bb1pfees70edxn` / `BB1PFEES70EDXN` (P2A, 14 chars) | Bech32 | length ≠ 34 (`56bb917`; rejected by the old `> 35` rule) |
| 34-char P2PKH starting with `BB…` (e.g. `BB14LgfSwWKJ21wXrQckETydDwjHy5qUQ4`) | Base58 | length == 34 |

Apply the `length != 34` gate **globally** in `DecodeDestination` whenever the HRP prefix matches. It is required for main-blu `bb`, and is harmless for Bitcoin `bc` / `tb` / `bcrt` (those HRPs do not collide with 34-character Base58 P2PKH the way `bb` does; standard addresses keep lengths ≠ 34).

Also port the upstream test vectors from `56bb917`:

- `src/test/data/key_io_valid.json` — Blu Bech32 / Base58 collision cases (with `"chain": "main-blu"` once that chain exists).
- `test/functional/rpc_validateaddress.py` — P2A lower/upper and 34-char `BB…` P2PKH cases when running on main-blu (or equivalent unit coverage if functional main-blu RPC is not yet practical).

### 5. Init, tools, docs, migration

- `src/init.cpp`: default-port help that instantiates all chain params (including `-blu`).
- `bitcoin-util getchainparams`: emit Blu fields; add golden JSON under `test/functional/data/util/`.
- User docs: `doc/bitcoin-conf.md`, `doc/files.md`, man pages, `share/examples/bitcoin.conf` — `-blu`, `-chain=main-blu`, `[main-blu]`, `blu/` data path, and migration notes.
- Cross-link from `doc/bitcoin-blu/btc-chain-name.md` that Blu names are implemented here.

### 6. What not to change

- Bitcoin `main-btc` consensus, ports, magic, genesis, prefixes, and datadir layout.
- Halving interval, block subsidy schedule, PoW retarget math, and `MAX_MONEY`.
- Bitcoin `testnet4` / `signet` / `regtest`.
- Qt branding / icons / network style, kernel `btck_ChainType`, and default Application Support product name — see `doc/bitcoin-blu/branding.md`.
- Automatic datadir migration (documentation only).
- `test-blu` or Blu-regtest (follow-up; see `doc/bitcoin-blu/test-blu.md`).

## Test plan

### Unit

| Area | Where | Cover |
| --- | --- | --- |
| Chain selection | `src/test/argsman_tests.cpp` | `-chain=main-blu`; reject conflicting network flags |
| Params sanity | extend pow/validation tests or add `src/test/chainparams_blu_tests.cpp` | genesis hash/merkle, magic, port `8343`, HRP `bb`, base58 prefixes |
| Magic mapping | same | `GetNetworkForMagic(f9beb5da)` → `MAIN_BLU` |
| Key I/O | `contrib/testgen/gen_key_io_test_vectors.py` + `src/test/data/key_io_valid.json` | vectors with `"chain": "main-blu"`, including `56bb917` collision / P2A cases |
| `DecodeDestination` HRP | `src/test/key_io_tests.cpp` / valid JSON | 34-char `BB…` P2PKH → Base58; `bb1pfees70edxn` → Bech32 P2A |
| Wallet coin type | `src/wallet/test/` | new descriptors use `/4353123h/`; legacy `/0h/` still loads on main-blu |
| Signmessage | existing signmessage / util tests | Blu magic signs/verifies on main-blu only |
| `IsTestChain` | params / mempool / versionbits callers as needed | main-blu is not a test chain |
| `-blu` flag | `src/test/argsman_tests.cpp` | `-blu` ≡ `main-blu`; conflicts with other network flags |

### Functional

| Area | Where | Cover |
| --- | --- | --- |
| `getchainparams` | `getchainparams-main-blu.json` + `bitcoin-util-test.json` | chain, magic, ports, genesis, HRP |
| Config / datadir | `test/functional/feature_config_args.py` | `[main-blu]`, `main-blu.rpcport=…`, data under `blu/` |
| P2P magic | `test/functional/test_framework/messages.py` | `MAGIC_BYTES["main-blu"] = b"\xf9\xbe\xb5\xda"` |
| Assumeutxo table | `test/functional/feature_assumeutxo.py` | Blu magic ↔ `main-blu` name if listed |
| Cross-chain wallet | `test/functional/wallet_crosschain.py` | wallet from another genesis rejected on main-blu |
| Signer mocks | `test/functional/mocks/signer.py` | accept `--chain=main-blu` |
| `validateaddress` | `test/functional/rpc_validateaddress.py` (or Blu-specific equivalent) | port `56bb917` cases: P2A lower/upper, 34-char `BB…` P2PKH |

No Blu-regtest in this PR. Prefer unit tests and `getchainparams` / config / key-I/O / cross-chain wallet coverage for main-blu.

## Live chain snapshot

Scanned on this Mac from a synced `bitcoinblu-cli` node (`/Satoshi:28.3.3/`, datadir `~/Library/Application Support/Bitcoin-Blu`), 2026-12-10; assumevalid refreshed 2026-12-11:

| Field | Value (first scan / refresh) |
| --- | --- |
| Tip height | `59962` → later `59964` → `59980` (at assumevalid refresh) |
| Tip hash (at assumevalid planning) | `000000000000000a746266126e0b25c9cf4da0a63d761f9696812cb5787eacd9` |
| Tip `chainwork` (height `59962`) | `00000000000000000000000000000000000000000000026ece39ed01024a8d0b` |
| Difficulty | `~8.26e7` |

**Accepted** assumevalid / min-work (height `59977`):

| Param | Value |
| --- | --- |
| `nMinimumChainWork` | `00000000000000000000000000000000000000000000026f1818392e40d9358a` (work at height `59977`) |
| `defaultAssumeValid` | `000000000000002ba3f50321a728278256912e7b8cb72e8073e5b25c0ec66bae` (hash at height `59977`) |

**Accepted** checkpoints:

| Height | Hash |
| --- | --- |
| `11111` | `000000000005479abe17ce54fad6c1b127b3afd63569fa58ed9678fac972970c` |
| `33333` | `00000000000000cdb8a858898d8b0e1635a5b53e72a8e4d6f25f6929d1fb904a` |
| `48500` | `000000000000000430e48c7a3fdc279c6ea903c3cf82c7fa9285486d5c5f7b62` |
| `59977` | `000000000000002ba3f50321a728278256912e7b8cb72e8073e5b25c0ec66bae` |

**Accepted** assumeutxo (from `dumptxoutset` at height `59977`):

| Field | Value |
| --- | --- |
| `hash_serialized` / `txoutset_hash` | `bce3f91e413d273f0919f6bd728973cf0975e7874f24fc9b39200704c7f53af1` |
| `m_chain_tx_count` / `nchaintx` | `109061` |
| `blockhash` | `000000000000002ba3f50321a728278256912e7b8cb72e8073e5b25c0ec66bae` |

**Accepted** `chainTxData` from `getchaintxstats 4096` (refreshed same day; tip height `59964`):

| Field | Value |
| --- | --- |
| `nTime` | `1796904991` |
| `tx_count` | `108900` |
| `dTxRate` | `0.002367405194156583` |
| Window final block | `000000000000002c9d8c4033e47dcf857140f36504c6b2da77a8b6b017bff1e4` @ `59964` |

```cpp
chainTxData = ChainTxData{
    // Data from RPC: getchaintxstats 4096 <window_final_block_hash>
    .nTime    = 1796904991,
    .tx_count = 108900,
    .dTxRate  = 0.002367405194156583,
};
```

Re-scan and bump assumevalid / `chainTxData` before release if the tip has moved far.

Connected peers observed at scan time (include in the first fixed-seed set along with upstream’s three): `139.59.151.216:8343`, `149.28.172.133:8343`. Skip non-default-port / ephemeral addrs from `getnodeaddresses` unless manually verified.

## Seeds

Yes — create Blu’s own seed pipeline, separate from Bitcoin’s large `chainparams_seed_main`.

1. Add `contrib/seeds/nodes_main_blu.txt` (one `host:8343` per line).
2. Extend `contrib/seeds/generate-seeds.py` (or a thin Blu wrapper) to emit `chainparams_seed_main_blu[]`.
3. Prefer a dedicated `src/chainparamsseeds_blu.h` included only by Blu params, so Bitcoin’s autogenerated `chainparamsseeds.h` stays untouched.
4. Initial seed list for the first PR:
   - Upstream Blu: `139.59.206.162:8343`, `170.64.246.225:8343`, `129.212.170.232:8343`
   - Local scan (synced peers on `:8343`): `139.59.151.216:8343`, `149.28.172.133:8343`
   - Drop clear junk (wrong ports, ephemeral mobiles) if more addrs are pulled from `getnodeaddresses`.
5. `CMainBluParams` loads `vFixedSeeds` from `chainparams_seed_main_blu` and keeps `vSeeds` DNS entry `dnsseed.bitcoin-02.net.`.

Regenerate when the Blu peer set grows; the short curated list above is enough for the first PR.

## Migration

Upstream Bitcoin-Blu stores mainnet data in the **base** datadir (empty path suffix). This app stores main-blu under `blu/`.

**No automatic migration** in code. Full operator guide: `doc/bitcoin-blu/migrate-28-to-32.1.md`. Summary (release notes + `doc/files.md` / this file):

1. Stop the old node.
2. Create `<datadir>/blu/`.
3. Move Blu chain files into it: at least `blocks/`, `chainstate/`, `peers.dat`, `banlist.json`, `mempool.dat`, `fee_estimates.dat`, indexes, and Blu wallets as needed.
4. Keep / adapt config: map old defaults to `-blu` or `-chain=main-blu`, and `[main-blu]` sections. Old `bitcoinblu.conf` options that are chain-agnostic can stay at top level.
5. Start the new binary with `-blu` (or `-chain=main-blu`).

Do **not** leave Blu `blocks/` / `chainstate/` in the base datadir: that path is Bitcoin `main-btc` in this app and would look like a corrupt or foreign chain.

Default product datadir naming (`Bitcoin` vs `Bitcoin-Blu`) is separate and deferred to `doc/bitcoin-blu/branding.md`.

## Suggested implementation order

1. `ChainType::MAIN_BLU` + string + `LIST_CHAIN_NAMES` + `-blu` + base params (`blu/`, RPC `8342`).
2. Full `CMainBluParams` + factories + magic mapping + `IsTestChain` fix + height-59977 work/assumevalid + Blu seed header (5 curated peers).
3. Global `DecodeDestination` length gate (`56bb917` final rule) + key_io / validateaddress vectors.
4. Unit tests for genesis/params/selection/`-blu`.
5. Wallet: default `4353123h`, still accept `0h` + signmessage magic.
6. Functional golden files, config/datadir tests, `MAGIC_BYTES`, **manual** migration notes in user docs.
7. Branding / kernel C API / default app datadir name → later, per `doc/bitcoin-blu/branding.md`.

## Decisions (resolved)

| Topic | Decision |
| --- | --- |
| Datadir subdirectory | `blu` |
| CLI flag | ship `-blu` |
| Fixed seeds | own Blu seed file; upstream 3 + 2 scanned `:8343` peers |
| Work / assumevalid | height `59977` values from local synced node |
| Assumed sizes | ~2× today’s disk (~132 MiB / ~4 MiB guide); GiB fields `1` / `1` |
| Qt / kernel / app datadir name | deferred to `branding.md` |
| Upstream migration | docs only — no automatic relocate |
| Coin type | both `0h` and `4353123h` |
| Scope | main-blu only |
| Address decode | `7b7de475` / `56bb917`; apply `length != 34` gate **globally** |
| `IsTestChain()` | allow-list `MAIN` + `MAIN_BLU` |
| `chainTxData` | from scanned `getchaintxstats 4096` (values above) |
| Prune / headers-sync | `nPruneAfterHeight = 100000`; production `HeadersSyncParams` like Bitcoin main in this tree |
