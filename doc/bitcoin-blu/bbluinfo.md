# bbluinfo P2P / RPC

Port the upstream Bitcoin-Blu **bbluinfo** feature from [bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu) **28.3.3** into this dual-coin **32.1** tree so Blu peers can exchange a short operator-configured string (donation address, contact, etc.).

Source behaviour: P2P PR / commits under “P2P bbluinfo Exchange” on upstream (`askbbluinfo` / `sendbbluinfo`, RPC `askbbluinfo` / `listbbluinfo`, `-bbluinfo=<str>`).

Related product gap list: `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md`.

## Goal

1. Peers can request our configured string with P2P `askbbluinfo`; we reply with `sendbbluinfo`.
2. We can request a peer’s string via RPC `askbbluinfo` and read cached replies via RPC `listbbluinfo`.
3. Operators set the local reply with `-bbluinfo=<str>` (max 256 bytes).

Wire format and command names must stay **byte-compatible with 28.3.3** so this node interops with the live Blu network.

**Active only on main-blu** (`-blu` / `-chain=main-blu`). Not on `test-blu`, Bitcoin chains, or other networks.

## Non-goals

- Qt UI for editing/displaying bbluinfo (optional later; not required for protocol parity).
- Auto-push of bbluinfo on connect (upstream is pull-only: ask → send).
- Extending `getpeerinfo` — first PR uses **`listbbluinfo` only** (no `bbluinfo` field on `getpeerinfo`).
- Enabling on `-testblu` / `test-blu` (out of scope unless a later decision revisits).
- Replacing this with BIP 434 `feature` negotiation — **do not**. Live peers speak `askbbluinfo` / `sendbbluinfo`.
- Blu-testnet4 / Blu-signet / Blu-regtest (intentionally out of project scope).

## Wire protocol

| Direction | Message type | Payload |
| --- | --- | --- |
| Request | `askbbluinfo` | Empty string serialized the same way upstream sends (`NetMsg::Make(..., std::string{})`), or empty body tolerated |
| Response | `sendbbluinfo` | One `std::string` via `LIMITED_STRING(..., 256)` |

Rules:

- Payload is a length-limited string only (**no UTF-8 validation**), same as upstream — max **256** bytes.
- On `askbbluinfo` **when running main-blu**:
  - If `-bbluinfo` is **set** (including explicitly set to empty string `bbluinfo=`): reply with `sendbbluinfo` carrying that value.
  - If `-bbluinfo` is **unset**: **ignore** the ask (no `sendbbluinfo` reply). *Divergence from upstream 28.3.3, which always replies (often empty).*
- On `sendbbluinfo` **when running main-blu**: deserialize up to 256 bytes; **always overwrite** the per-peer cache (including overwriting a previous non-empty value with `""` when the peer sends empty / empty body).
- Deserialize failures: log only; do not disconnect; leave the previous cache value unchanged.
- Do **not** require a service bit or protocol-version bump; unknown peers that do not implement the commands simply never answer.

### Message-type registration

In `src/protocol.h`:

- Add `NetMsgType::ASKBBLUINFO` (`"askbbluinfo"`) and `NetMsgType::SENDBBLUINFO` (`"sendbbluinfo"`).
- Append both to `ALL_NET_MESSAGE_TYPES` (after `FEATURE` is fine; keep comments in sync with the array order rule).

Fuzz / transport tests that iterate `ALL_NET_MESSAGE_TYPES` pick these up automatically.

## Config / init

| Item | Spec |
| --- | --- |
| Arg | `-bbluinfo=<str>` |
| Help | String to respond with when peers request bbluinfo on main-blu (e.g. donation address, max 256 chars) |
| Category | `OptionsCategory::OPTIONS` (same as upstream) |
| Max length | **256** bytes — reject at init if longer (`InitError`); no encoding checks |
| Default | **unset** → do not reply to `askbbluinfo` |
| Explicit empty | `-bbluinfo=` / `bbluinfo=` → reply with empty string (arg is set) |
| Config file | Prefer `[main-blu]` section; also allowed globally when the process runs `-blu` |

### Storage of local string (**32.1 fit — decided**)

Do **not** port upstream’s process-global `strBbluinfo` (`net.cpp` / `extern` in `net.h`). Use `PeerManager::Options`:

1. Add `std::optional<std::string> bbluinfo` (or equivalent set-flag + string) to `PeerManager::Options`.
2. Read `-bbluinfo` in `init` when constructing peerman options; enforce the 256-byte cap and main-blu-only check there; leave optional empty when arg unset.
3. Handlers in `net_processing` reply only when the optional is engaged; payload may still be empty if the operator set `-bbluinfo=`.

Operator config is unchanged: `-bbluinfo=` / `[main-blu] bbluinfo=` (this is internal wiring only).

### `-bbluinfo` on non–main-blu

If `-bbluinfo` is set but the selected chain is not `main-blu`, **fail init** with a clear error (feature is main-blu-only). Avoid silent no-ops.

## Net processing

### Per-peer cache

On the internal `Peer` object (same place upstream added fields):

- `Mutex m_bbluinfo_mutex`
- `std::string m_bbluinfo_received GUARDED_BY(m_bbluinfo_mutex)`

### `CNodeStateStats`

Add `std::string bbluinfo` and fill it in `GetNodeStateStats` under the peer lock (copy of `m_bbluinfo_received`). Used by `listbbluinfo` only — **not** exposed on `getpeerinfo` in the first PR.

### Handlers

In the main `ProcessMessage` if-chain:

1. **`askbbluinfo`**: if not `MAIN_BLU`, ignore. If `MAIN_BLU` and `-bbluinfo` unset, ignore. If `MAIN_BLU` and `-bbluinfo` set: log; `MakeAndPushMessage(pfrom, NetMsgType::SENDBBLUINFO, m_opts.bbluinfo);` return.
2. **`sendbbluinfo`**: if not `MAIN_BLU`, ignore. If `MAIN_BLU`: parse `LIMITED_STRING` ≤ 256 (empty body → empty string); **overwrite** `m_bbluinfo_received`; return.

No misbehavior score for bad payloads. **DoS posture (decided):** no per-peer rate limit; ignore bad payloads; reply only when `-bbluinfo` is set on main-blu.

Implementation note for “set vs unset”: store an `std::optional<std::string> bbluinfo` on `PeerManager::Options` (or a bool `bbluinfo_set` + string) so explicit empty is distinguishable from unset.

## RPC

Register in `src/rpc/net.cpp` under the `network` category (next to other peer RPCs).

Both RPCs require the node to be on **main-blu**; otherwise return a JSON-RPC error stating bbluinfo is only available with `-blu` / `-chain=main-blu`.

### `askbbluinfo`

- Args: `"address"` (string, required) — peer `addr` as shown in peer listings (e.g. `"192.168.0.6:8343"`).
- Find connected peer by **exact** `CNodeStats::m_addr_name` only (same as upstream; no `nodeid` overload in this PR).
- Error `RPC_CLIENT_NODE_NOT_CONNECTED` if missing.
- Push `askbbluinfo` with empty string payload to that node.
- Result object: `id`, `addr`, `status` (e.g. request sent; use `listbbluinfo` for the reply).

### `listbbluinfo`

- Args: none.
- For each connected peer with `GetNodeStateStats`, return `{ id, addr, bbluinfo }` (`bbluinfo` empty until a `sendbbluinfo` was received; empty string if the peer replied empty — **override** semantics).

Do not block waiting for the reply inside `askbbluinfo` (async, same as upstream).

Do **not** add a `bbluinfo` field to `getpeerinfo` in this PR.

## Docs / examples

- `share/examples/bitcoin.conf`: commented `#bbluinfo=` under `[main-blu]`.
- Man pages / help text pick up `-bbluinfo` from `init` arg registration.
- Short note in `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md` once implemented (move row from “deferred” to “have”).

## Tests

### Unit / fuzz

- Message types present in `ALL_NET_MESSAGE_TYPES` (existing fuzz coverage).
- Optional: init rejects overlong `-bbluinfo`; init rejects `-bbluinfo` when chain is not main-blu.

### Functional

Use **`-blu` / main-blu** nodes (not regtest): two nodes with clean datadirs, `-blu`, connect to each other — no full IBD required for this message exchange.

1. Node A: `-blu -bbluinfo=hello-blu`. Node B: `-blu`. B connects to A.
2. B calls `askbbluinfo` with A’s exact `addr`; `listbbluinfo` (short wait/retry) shows `hello-blu`.
3. A with `-blu` but **no** `-bbluinfo`: B’s ask gets **no** `sendbbluinfo` (cache stays empty).
4. A with `-blu -bbluinfo=` (explicit empty): B’s ask gets empty reply; `listbbluinfo` shows `""`.
5. Peer sends empty `sendbbluinfo` after a non-empty value → cache **overwritten** to `""`.
6. Overlong `-bbluinfo` (257+): node fails to start.
7. `-bbluinfo=…` without `-blu` (e.g. default `main-btc` or `-testblu`): node fails to start.
8. RPC `askbbluinfo` / `listbbluinfo` on non–main-blu: RPC error.

## Implementation order

1. `protocol.h` message types + `ALL_NET_MESSAGE_TYPES`.
2. `Peer` fields + `CNodeStateStats` + `ProcessMessage` handlers (main-blu gate) + local string on `PeerManager::Options::bbluinfo`.
3. `init`: `-bbluinfo` arg + length check + **main-blu-only** check + set `PeerManager::Options::bbluinfo`.
4. RPC `askbbluinfo` / `listbbluinfo` (main-blu check) + register — **no** `getpeerinfo` change.
5. Functional test on `-blu` + example conf comment under `[main-blu]`.
6. Update `compare-28.3.3-vs-32.1.md` status row.

## Decisions

| Topic | Decision |
| --- | --- |
| Wire names / payload | **Identical to 28.3.3** for interoperability |
| Use BIP 434 `feature` instead | **No** |
| Max length / encoding | **256** bytes; **no UTF-8 check** (upstream) |
| Chains | **main-blu only** (`-blu` / `-chain=main-blu`); not test-blu or Bitcoin |
| `-bbluinfo` on wrong chain | **InitError** |
| `-bbluinfo` unset | **Ignore** inbound `askbbluinfo` (no empty reply) — *not* upstream |
| `-bbluinfo=` (explicit empty) | Reply with empty `sendbbluinfo` |
| Empty / cleared peer reply | **Overwrite** cache (including to `""`) |
| RPC peer lookup | **Exact `m_addr_name` only** (upstream; no `nodeid`) |
| Auto-announce on connect | **No** (pull-only) |
| `getpeerinfo` field | **No** — first PR is `listbbluinfo` only |
| DoS / rate limit | **Keep upstream** — no throttle; ignore bad payloads |
| Local string storage | **`PeerManager::Options` optional string** (no net global) |
| Qt | Out of scope |

## Related

- `doc/bitcoin-blu/compare-28.3.3-vs-32.1.md` — feature gap vs 28.3.3
- `doc/bitcoin-blu/branding.md` — product identity (separate)
- `doc/bitcoin-blu/main-blu.md` / `test-blu.md` — chain selection
- Upstream: [bitcoin-blu/bitcoin-blu](https://github.com/bitcoin-blu/bitcoin-blu) (`src/protocol.h`, `net_processing.*`, `rpc/net.cpp`, `-bbluinfo` in `init.cpp`)
