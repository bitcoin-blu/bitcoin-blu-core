# Migrating from Bitcoin-Blu 28.x to bitcoin-blu-core 32.1

Operator guide: move from the single-coin fork
[bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu) (**28.x**, typically **28.3.3**)
to this dual-coin tree (**32.1**, branch `blu/32.x`), based on Bitcoin Core **v32.1**.

Feature comparison: `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md`.  
Chain details: `doc/bitcoin-blu/main-blu.md`, `doc/bitcoin-blu/test-blu.md`.  
Planned product rename (binaries / conf / default chain): `doc/bitcoin-blu/branding.md`.

**There is no automatic migration.** Stop the old node, move data, adapt config, start with the correct chain flags.

## What changes

| Topic | 28.x (Bitcoin-Blu) | 32.1 (this tree, today) |
| --- | --- | --- |
| Model | Blu only (Bitcoin networks replaced) | Bitcoin **and** Blu in one binary |
| Base platform | Bitcoin Core ~28.x | Bitcoin Core **v32.1** |
| Default chain | Blu mainnet | `main-blu` |
| Blu mainnet | Default / base datadir | `-blu` / `-chain=main-blu` → data in `blu/` |
| Blu testnet | `-testnet` → `testnet3/` | `-testblu` / `-chain=test-blu` → data in `test-blu/` |
| Bitcoin networks | Not available as Bitcoin | `main-btc`, `-testnet` (`test-btc`), testnet4, signet, regtest |
| Product datadir | `~/.bitcoin-blu`, `…/Bitcoin-Blu` | Bitcoin-style `~/.bitcoin`, `…/Bitcoin` (Blu under subdirs) |
| Config (today) | `bitcoinblu.conf` | `bitcoinblu.conf` |
| Binaries (today) | `bitcoinblu-*` | `bitcoinblu-*` |
| Blu-testnet4 / Blu-signet / Blu-regtest | Present | **Not supported** — intentional |

Consensus for **main-blu** / **test-blu** (magic, ports, genesis, HRP `bb` / `tt`) matches the live 28.x networks. Addresses and keys remain valid when opened on the matching chain.

## Before you start

1. **Fully stop** 28.x (`bitcoinblu-d` / Qt). Confirm no lock on the datadir.
2. **Backup** the whole 28.x datadir (including wallet files / seeds).
3. Note your OS datadir:
   - Linux: `~/.bitcoin-blu/`
   - macOS: `~/Library/Application Support/Bitcoin-Blu/`
   - Windows: `%APPDATA%\Bitcoin-Blu\`
4. Choose the 32.1 datadir (default Bitcoin-style, or `-datadir=`). Call it `<datadir>` below (e.g. `~/.bitcoin`).

Do **not** point 32.1 at the 28.x datadir and start without rearranging paths — base / `testnet3/` mean different chains here.

## Migrate Blu mainnet (main-blu)

On 28.x, Blu main lives in the **base** of the Blu product datadir.

1. Create `<datadir>/blu/`.
2. Move from the 28.x base datadir into `<datadir>/blu/` at least:
   - `blocks/`, `chainstate/`
   - `peers.dat`, `banlist.json`, `mempool.dat`, `fee_estimates.dat`
   - indexes (e.g. `indexes/`), and Blu **wallets** (see [Wallets and BIP44 coin type](#wallets-and-bip44-coin-type-main-blu) below)
3. Do **not** leave Blu `blocks/` / `chainstate/` in `<datadir>/` root — that path is Bitcoin **`main-btc`** on 32.1.
4. Start:
   ```bash
   bitcoind -blu
   # or: bitcoind -chain=main-blu
   ```
5. Optional: `-datadir=<path>` if not using the default Bitcoin-style folder.

## Migrate Blu testnet (test-blu)

On 28.x, Blu test lives under **`testnet3/`** (often started with `-testnet`).

1. Create `<datadir>/test-blu/`.
2. Move Blu test files from `…/testnet3/` into `<datadir>/test-blu/` (same file set as main: blocks, chainstate, peers, wallets, …).
3. Do **not** leave Blu test chainstate in `testnet3/` — on 32.1 that directory is Bitcoin **`test-btc`**.
4. Start:
   ```bash
   bitcoind -testblu
   # or: bitcoind -chain=test-blu
   ```
5. Do **not** use `-testnet` for Blu; that selects Bitcoin testnet3.

## Wallets and BIP44 coin type (main-blu)

Moving wallet files into `blu/` is enough for most operators: existing descriptor wallets and address history keep working. What can surprise people is the **BIP44 coin-type** in HD paths.

**Background.** BIP44 paths look like `m / purpose' / coin_type' / account' / …`. The `coin_type'` slot identifies the asset.

| Source | Coin type in path | Meaning |
| --- | --- | --- |
| Early Bitcoin-Blu 28.x wallets | **`0h`** | Same slot Bitcoin uses for BTC mainnet. Upstream Blu reused `0` before a dedicated type was registered. |
| Registered Blu (SLIP-0044) | **`4353123h`** (`0x426c63`, “BBLU”) | Official Blu mainnet coin type. |
| This tree (32.1) on **main-blu** | **Both** | New wallets default to **`4353123h`**; wallets/descriptors that still use **`0h`** still load and work. |
| **test-blu** | **`1h`** | Normal test-chain type (same idea as Bitcoin testnet). Not `4353123h`. |

**What you should do when migrating from 28.x**

1. **Copy the wallet directory/files** with the chain data into `<datadir>/blu/` (or `test-blu/`). Do not create a brand-new empty wallet and expect old funds to appear — restore/move the wallet that already has your descriptors or keys.
2. **Do not re-derive from seed into a new wallet unless you know the path.** A seed restored with the *wrong* coin type (`4353123h` vs `0h`) produces **different addresses** and will look empty even though the seed is correct.
3. If your 28.x wallet used **`…/0h/…`** descriptors: open that same wallet on 32.1 **main-blu**. The node is built to **accept legacy `0h`**. You do **not** need to rewrite paths to `4353123h` to spend.
4. If you **create a new** main-blu wallet on 32.1: it will use **`4353123h`**. That is correct for new funds; it is **not** a drop-in replacement for an old `0h` account from the same seed unless you also import the old `0h` descriptors/accounts.
5. **Hardware / external signers:** if the device was set up for Blu with `0h`, keep using `0h` accounts on main-blu. If it was set up with SLIP-0044 `4353123h`, use that. This tree accepts both on main-blu; the signer and the wallet descriptors must agree.
6. **test-blu:** use/move wallets that derive at **`1h`**. Do not expect a main-blu (`0h` / `4353123h`) wallet to be valid on test-blu or the reverse.
7. **Never load a Blu wallet on `main-btc` (or Bitcoin testnet) expecting it to work.** Different genesis and address rules; 32.1 rejects cross-chain wallets.

**Practical rule:** migrate by **moving the existing wallet files** onto the matching chain (`blu/` + `-blu`, or `test-blu/` + `-testblu`). Only invent new descriptors/coin types when you intentionally start a **new** account.

## Config mapping

| 28.x | 32.1 |
| --- | --- |
| Default = Blu main | Pass `-blu` / `-chain=main-blu` (required while default is `main-btc`) |
| `-testnet` = Blu test | `-testblu` / `-chain=test-blu` |
| `bitcoinblu.conf` | Copy options into `bitcoin.conf` (or `-conf=…`). After branding: default may be `bitcoinblu.conf` again |
| `[main-blu]` / `[test-blu]` sections | Still valid when those chains are selected |
| Network-specific ports / bind | Prefer sectioned options or explicit `-rpcport` / `-port` for the chain you run |

`-blu` and `-testblu` are mutually exclusive with other network flags (`-testnet`, `-signet`, `-regtest`, `-testnet4`, …).

Example:

```conf
# bitcoin.conf (32.1 today)
# Start with: bitcoind -blu

[main-blu]
# bbluinfo=my-node-label   # optional; main-blu only
```

## Networks you cannot bring over

These exist on 28.x but **not** on 32.1:

- Blu-testnet4
- Blu-signet
- Blu-regtest

Do not expect those datadir layouts or flags to work. Use **main-blu** / **test-blu** only for Blu.

## After start — sanity checks

```bash
bitcoin-cli -blu getblockchaininfo
# "chain": "main-blu"

bitcoin-cli -testblu getblockchaininfo
# "chain": "test-blu"
```

Confirm tip / block count matches your 28.x backup expectations, wallets load, and peers connect (DNS + fixed seeds; allow ~60s for fixed-seed fallback if DNS is off).

## Branding roadmap (not required for chain migration)

`branding.md` plans: `bitcoinblu-*` binaries, `bitcoinblu.conf`, default chain **`main-blu`**, Blu Qt chrome. Datadir layout stays Bitcoin-style + `blu/` / `test-blu/`.  
Migrate **data paths and flags** using this doc; treat binary/conf/default-chain renames as a later packaging step.

## Related

- `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md`
- `doc/bitcoin-blu/main-blu.md` — Migration
- `doc/bitcoin-blu/test-blu.md` — Migration
- `doc/bitcoin-blu/branding.md`
- `doc/bitcoin-blu/bbluinfo.md`
