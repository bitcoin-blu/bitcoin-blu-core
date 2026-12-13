# Branding and product identity

Product naming, packaging, and UI identity for this dual-coin **32.1** tree. Chain selection / consensus: `doc/bitcoin-blu/main-blu.md`, `doc/bitcoin-blu/test-blu.md`. Comparison vs upstream: `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md`.

Upstream asset source (Blu icons, same `bitcoin*` filenames): local checkout `/Users/alainhelfesntein/repositories/bitcoin-blu` or [bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu).

## Decisions (locked)

| Topic | Decision |
| --- | --- |
| Product posture | **Always look like Bitcoin-Blu** (Qt names, icons, labels) — including when the selected chain is Bitcoin (`main-btc`, `test-btc`, …) |
| Default chain | **`main-blu`** (equivalent to `-blu` / `-chain=main-blu`). Operators select Bitcoin with `-chain=main-btc` (or other Bitcoin network flags) |
| Default datadir product folder | **Keep Bitcoin-style** OS folder (`~/.bitcoin/`, `Application Support/Bitcoin/`, …). Blu data stays under `blu/` / `test-blu/` (not `.bitcoin-blu` / `Bitcoin-Blu`) |
| Binaries / packages | **Rename** to upstream-style `bitcoinblu-*` (`bitcoinblu-d`, `bitcoinblu-cli`, `bitcoinblu-qt`, …) |
| Config filename | **Rename** default to `bitcoinblu.conf` |
| Legacy `bitcoin.conf` | **Docs-only** — default reads `bitcoinblu.conf` only. Operators keep a legacy file via `-conf=bitcoin.conf`. No auto-fall-back / warn-if-missing in the branding PR |
| Unit ticker (GUI amounts) | **Chain-aware**: **BTC** on `main-btc` / `test-btc`; **BBLU** on `main-blu` / `test-blu`. Product chrome stays Bitcoin-Blu always |
| Subunits (GUI) | **Mirror Core ladder** on Blu: `BBLU` / `mBBLU` / `uBBLU` / `sat` (same 1e-8 base as BTC sats). Bitcoin chains keep `BTC` / `mBTC` / `uBTC` / `sat` |
| Payment URI / MIME | **Prefer `bitcoinblu:`** when creating/copying URIs on Blu chains; keep **`bitcoin:`** on Bitcoin chains. Still **accept `bitcoin:` on parse** (incl. Blu addresses). Register `bitcoinblu:` handlers in packaging where applicable |
| Qt settings org | **Docs-only** — new org `BitcoinBlu` (domain `bitcoin-blu.com`). Do **not** one-shot import prior `Bitcoin` / Bitcoin Core `QSettings`. Release notes: GUI settings reset |
| Rename depth | **Same change** — full packaging rename in the branding PR: install names, man pages, shell completions, Guix/package metadata, and Kernel `btck_ChainType` Blu enums (not a follow-up) |
| String thoroughness | **All user-facing for main-blu** — Qt, CLI help, RPC help/errors, man pages, and other operator-visible text. On `main-blu` / `test-blu`, amounts and coin wording use Blu (`BBLU` / Bitcoin-Blu). Do **not** require rewriting internal identifiers, log tags, or source symbols |
| Icons | **Copy upstream Blu icons** for the **whole app** (not chain-dependent) |
| First branding PR scope | **One change**: icons + Qt names/org/plist + binary/package rename (full depth) + `bitcoinblu.conf` + default chain `main-blu` + datadir docs / path wiring + all user-facing Blu strings for Blu chains + Kernel `btck_ChainType` Blu enums |
| Auto-migrate datadirs | **No** — docs only |
| Blu-testnet4 / signet / regtest branding | **Out of scope** (those networks are not in this project) |

Clarification on “datadir in the same change”: update `doc/files.md` / examples / any path helpers for the **status-quo** layout (`blu/`, `test-blu/` under a Bitcoin-style datadir). Do **not** switch the OS product folder to `Bitcoin-Blu` / `.bitcoin-blu`.

## Status (implemented)

| Area | Value |
| --- | --- |
| Client version string | **`v32.1.0-bblu.1`** (`CLIENT_VERSION_STRING`; Core triad unchanged at 32.1.0) |
| `CLIENT_NAME` | **Bitcoin-Blu** |
| Default chain | **`main-blu`** |
| Qt app names | `Bitcoin-Blu-Qt`, `Bitcoin-Blu-Qt-testnet`, `Bitcoin-Blu-Qt-test-blu`, … |
| Qt org / domain | `BitcoinBlu` / `bitcoin-blu.com` |
| Info.plist / bundle id | `Bitcoin-Blu-Qt` / `org.bitcoinblu.Bitcoin-Blu-Qt` |
| Icons / splash / tray | Upstream Blu assets (whole app) |
| Default datadir folder | Bitcoin-style (unchanged) |
| Chain subdirs | `blu/`, `test-blu/`, `testnet3/`, … (unchanged) |
| Binaries (install/`OUTPUT_NAME`) | `bitcoinblu-d`, `bitcoinblu-cli`, `bitcoinblu-qt`, … |
| Config | `bitcoinblu.conf` (legacy: `-conf=bitcoin.conf` only; no auto-read) |
| UI currency | Product always Bitcoin-Blu; ticker **BTC** / **BBLU** by chain; subunits mirror Core |
| Payment URI | Create **`bitcoinblu:`** on Blu; **`bitcoin:`** on Bitcoin; parse both |
| Qt `QSettings` org | **`BitcoinBlu`** — no import from old org |
| Kernel `btck_ChainType` | Includes `MAIN_BLU` / `TESTNET_BLU` |
| P2P UA comment | Built-in `bblu:1` |

## Implementation checklist

### 0. Default chain → `main-blu`

Change the process default from `main-btc` to `main-blu` so a bare `bitcoinblu-d` / `bitcoinblu-qt` start joins Blu mainnet (data under `blu/`).

- `ArgsManager` / chain selection default string and help text (`-chain=` default).
- Docs and examples: `share/examples/bitcoinblu.conf`, man pages, `doc/files.md`, `doc/bitcoin-conf.md` as needed.
- Tests that assume default `main-btc` must pass `-chain=main-btc` (or equivalent) explicitly.
- Bitcoin networks remain available via `-chain=main-btc`, `-testnet`, etc.

### 1. Qt names, org, domain, Info.plist

- `src/qt/guiconstants.h`: `QAPP_ORG_NAME=BitcoinBlu`, `QAPP_ORG_DOMAIN=bitcoin-blu.com`, `QAPP_APP_NAME_DEFAULT=Bitcoin-Blu-Qt`, plus testnet/testnet4/signet/regtest Blu-Qt names (match upstream pattern).
- `share/qt/Info.plist.in`: display name + bundle id for `Bitcoin-Blu-Qt`.
- `src/qt/networkstyle.cpp`: stop reusing bare Bitcoin app-name entries for `MAIN_BLU` / `TESTNET_BLU`; all networks use the Blu-Qt name set (product always reads as Bitcoin-Blu).

### 2. Icons / splash / tray

Copy from upstream into this tree (replace in place):

- `src/qt/res/icons/bitcoin.png` / `.ico` / `.icns`
- `src/qt/res/icons/bitcoin_testnet.ico` (and signet ico if present / needed)
- `src/qt/res/src/bitcoin.svg`
- `share/pixmaps/bitcoin{16,32,64,128,256}.png`, `share/pixmaps/bitcoin.ico`

Wire splash / tray through existing Qt resources (no chain-specific icon swap).

### 3. Datadir (layout unchanged; docs + consistency)

Keep:

| Chain | Subdir under process datadir |
| --- | --- |
| `main-btc` | `""` (base) |
| `main-blu` | `blu/` |
| `test-btc` | `testnet3/` |
| `test-blu` | `test-blu/` |

In the same PR: update `doc/files.md`, install notes, and migration blurb for operators coming from upstream `~/.bitcoin-blu` (manual move into Bitcoin-style datadir + `blu/` / `test-blu/`). No code auto-migration.

### 4. Binary / package rename (full depth, same PR)

Rename build outputs and packaging to `bitcoinblu-*` (daemon, cli, qt, tx, wallet, util), including man pages, completions, MSVC / CMake target install names, and Guix/package metadata — aligned with upstream naming. Do **not** split Guix/man/completions into a follow-up.

### 5. Config rename

- Default `BITCOIN_CONF_FILENAME` → `bitcoinblu.conf`.
- Example: `share/examples/bitcoinblu.conf` (or rename current example).
- Document `-conf=` and that `[main-blu]` / `[test-blu]` sections remain valid.
- **Docs-only legacy path**: release notes / `doc/bitcoin-conf.md` — rename `bitcoin.conf` → `bitcoinblu.conf`, or start with `-conf=bitcoin.conf`. Do **not** auto-fall-back or warn on missing `bitcoinblu.conf` in this PR.

### 6. User-facing strings / currency / examples / URI

- Product chrome always Bitcoin-Blu (Qt titles, about, org, icons) on every chain.
- **Qt settings**: `QAPP_ORG_NAME=BitcoinBlu`, `QAPP_ORG_DOMAIN=bitcoin-blu.com` — fresh settings; **no** migration from the old Bitcoin org (docs / release notes only).
- **On `main-blu` / `test-blu`**: all **user-facing** surfaces use Blu wording — Qt, CLI `-help`, RPC help/errors, man pages, example conf comments, and similar operator-visible text; display units **BBLU / mBBLU / uBBLU / sat**; examples `bb1…` / `tt1…`.
- **On Bitcoin chains**: units **BTC / mBTC / uBTC / sat**; Bitcoin address examples; product chrome still Bitcoin-Blu.
- **Payment URI**: emit/prefer `bitcoinblu:` on Blu chains; emit `bitcoin:` on Bitcoin chains; accept `bitcoin:` when parsing (Blu or Bitcoin address as appropriate). Wire desktop/MIME/URL-handler registration for `bitcoinblu:` in the same PR where packaging already touches those files.
- Out of scope for string rewrites: internal C++ identifiers, log category tags, wire/RPC method names that must stay stable for compatibility unless already renamed by packaging.

### 7. Kernel C API (same branding PR)

Add `btck_ChainType` Blu enums (`MAIN_BLU` / `TESTNET_BLU` or equivalent) in `bitcoinkernel` headers/wrappers in the **same** branding change — not deferred.

## Suggested PR structure (single change)

1. Default chain → `main-blu` (args + tests that assumed `main-btc`).
2. Copy Blu icon / pixmap / svg assets.
3. Qt guiconstants + networkstyle + Info.plist.
4. `bitcoinblu.conf` default + example + docs.
5. CMake/install rename to `bitcoinblu-*` + man/completions + Guix/package metadata.
6. All user-facing Blu strings + chain-aware ticker/examples.
7. Kernel `btck_ChainType` Blu enums.
8. `doc/files.md` + migration notes for datadir layout (Bitcoin-style + `blu/` / `test-blu/`).

## Related

- `doc/bitcoin-blu/main-blu.md` — main-blu + migration
- `doc/bitcoin-blu/test-blu.md` — test-blu + migration
- `doc/bitcoin-blu/migrate-28-to-32.1.md` — operator migration 28.x → 32.1
- `doc/bitcoin-blu/btc-chain-name.md` — `main-btc` / `test-btc`
- `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md` — feature comparison
- `doc/bitcoin-blu/bbluinfo.md` — P2P/RPC `bbluinfo` (done)
- Upstream: [bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu)
