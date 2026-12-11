# Branding and product identity (follow-up)

Items deferred from the first `main-blu` chainparams PR. Chain selection, consensus params, wallet coin types, and address decoding are specified in `doc/bitcoin-blu/main-blu.md`. This file tracks product naming, UI, and related API surface that should land in later changes.

## Out of scope for main-blu params PR

| Item | Notes |
| --- | --- |
| Qt network style / icons / window titles | `src/qt/networkstyle.cpp`, `guiconstants.h`, splash / tray branding |
| Qt dummy / example addresses | e.g. send-dialog examples using `bb1…` |
| Kernel C API chain enum | `btck_ChainType` / `bitcoinkernel_wrapper.h` value for main-blu |
| Default Application Support / datadir product name | Whether the dual-coin app defaults to `Bitcoin`, `Bitcoin-Blu`, or another directory name on each OS |
| Binary / package names | Keep one binary family for main-blu params; any `bitcoinblu-*` rename is a separate product decision |
| Currency display name / unit strings in UI | “Bitcoin” vs “Bitcoin-Blu” / `BBLU` labels |

## Kernel C API

When Blu is selectable via `-blu` / `-chain=main-blu`, decide whether `libbitcoinkernel` must expose a parallel enum value (e.g. `btck_ChainType_MAIN_BLU`) so external kernel users can construct Blu params without going through the full node args path.

Until then, in-process `CreateChainParams(ChainType::MAIN_BLU)` is enough for the node and most tests.

## Default datadir / Application Support

Upstream Bitcoin-Blu used a product datadir such as `~/Library/Application Support/Bitcoin-Blu` with Blu mainnet data in the **base** path.

This dual-coin app stores:

- Bitcoin `main-btc` → base datadir (`""`)
- Blu `main-blu` → `blu/` subdirectory

Open product questions for a later PR:

1. What is the **default** `-datadir` / OS app-support folder name for the combined binary?
2. How do release notes tell Bitcoin-Blu users to point at their old folder and manually move chainstate into `blu/` (see Migration in `main-blu.md`)?
3. Should macOS/Windows/Linux packages register a distinct app id / plist name from Bitcoin Core?

Do **not** auto-migrate chain data; documentation only (decided for main-blu).

## Suggested follow-up order

1. Document default datadir / app-support choice and update install / files docs.
2. Qt branding + `bb` example addresses once main-blu runs in GUI QA.
3. Kernel `btck_ChainType` if external kernel consumers need Blu.
4. Optional package / binary naming if product marketing requires it.

## Related

- `doc/bitcoin-blu/main-blu.md` — chain implementation
- `doc/bitcoin-blu/test-blu.md` — test-blu implementation
- `doc/bitcoin-blu/btc-chain-name.md` — `main-btc` / `test-btc` rename
- `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md` — feature comparison vs upstream 28.3.3
- `doc/bitcoin-blu/bbluinfo.md` — P2P/RPC `bbluinfo` port
