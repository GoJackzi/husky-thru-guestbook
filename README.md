# husky-guestbook 🐺

A public guestbook service on the [Thru](https://thru.org) Betanet: an on-chain
C program anyone can sign, plus a dependency-free static web page that reads the
board live from Betanet RPC in the browser.

**Live frontend: https://husky-thru-guestbook.netlify.app/**

## Deployed on Betanet

- Program: `ta0BfgeRALzAdSEIchZuJf6OMlQtkPCdgTbhdk_85dwuWn`
  ([explorer](https://scan.thru.org/address/ta0BfgeRALzAdSEIchZuJf6OMlQtkPCdgTbhdk_85dwuWn?network=betanet))
- ABI account: `ta2Q2X3-PAVFG4Bev1pPgS85ur4lrQOeCswgwEmiu4TNZq` (revision 0)
- Board account: `taRCSO3RQ4gwOjVl5VCiH9ZvzFSzq00xz3-8Jf79C1ZsB1`
  ([explorer](https://scan.thru.org/address/taRCSO3RQ4gwOjVl5VCiH9ZvzFSzq00xz3-8Jf79C1ZsB1?network=betanet))
- Deployer / first signer: `tagxZM0C0t4Ta4wr3H7bUM11FU7VUi2CBlltWm2uRxJ17U`

Deploy tx: `tsjA43zBI5D1AG0DcsoMJIOK9KY7hnrpLSXtEUA7Xr5XR4TU6qrFsdF2jAlpTyTG8rwm0BLJG81LnPMmfhrzhABhz8`
· Board create tx: `tsD9gGeqcv6ekFyfMi1Qrm-rYA_eKswQQ2jjHqGg-SZJnd_MYO3STqkZAzxtltPnt0x2-sgXnXdmjv26Y4qXzbBCKw`
· First sign tx: `tsi8DYU8JWGXVA9C3HXkfVXq0zwdiWrj4a2RdGc_LGbr4kAYJmUOXnloyzxKy3hJgzNcDF_Vt_Y1eZHLPYH4XGCSEw`

## Sign the board

**In the browser (v2):** open the live frontend, tap **Connect wallet**,
type a message, tap **Sign with wallet**, and approve in Thru's wallet
window (it opens inline on the page). Signing uses the official `@thru/wallet@0.5.6` BrowserSDK, loaded as a single bundled file (`esm.sh/@thru/wallet@0.5.6?bundle`) and preloaded on page open — the unbundled build fans out into ~100 module requests and made Connect look dead
(pinned-version ESM from esm.sh, loaded only on connect) with Thru's hosted
wallet iframe (`https://app.tid.sh/embedded`). The wallet builds and signs
the transaction; the page submits the signed bytes and refreshes the board.
This page never sees keys or passkeys, has no backend, and stores nothing.

**Via CLI:** you need the [Thru CLI](https://thru.org/docs) and a Betanet
key funded with test THRU from the
[Developers faucet](https://dev.thru.org/faucet). The web page also
generates this command for any message; by hand:

```bash
# instruction = 01000000 0200 <message-len:u8> <message bytes>
# example below signs "gm from the guestbook!" (22 bytes)
thru txn execute --fee 0 --compute-units 100000 --state-units 10 --memory-units 10 \
  --fee-payer <your-key> \
  --readwrite-accounts taRCSO3RQ4gwOjVl5VCiH9ZvzFSzq00xz3-8Jf79C1ZsB1 \
  ta0BfgeRALzAdSEIchZuJf6OMlQtkPCdgTbhdk_85dwuWn \
  01000000020016676d2066726f6d20746865206775657374626f6f6b21
```

Note: `txn execute` needs explicit resource units — the 0 defaults fail in the VM.
Your fee-payer pubkey is recorded on-chain as the signer.

## Program

| Type | Name | Args |
| --- | --- | --- |
| 0 | create_board | `account_index: u16`, `seed: [u8; 32]`, `proof_size: u32`, `proof: [u8]` |
| 1 | sign | `account_index: u16`, `message_len: u8`, `message: [u8]` (max 64) |

Board account (138 bytes): `account_type` (1), `sign_count` (u64),
`creator_pubkey` (32), `last_signer_pubkey` (32), `last_message_len` (u8),
`last_message` (64 bytes, zero-padded). Full layout in
`program/guestbook.abi.yaml`. Each sign emits an event with the new
`sign_count` (u64 LE).

### Build

Prerequisites: Thru CLI, C SDK at `~/.thru/sdk/c/`, toolchain at
`~/.thru/sdk/toolchain/`.

```bash
thru dev toolchain install
thru dev sdk install c
cd program
thru abi analyze --files guestbook.abi.yaml   # validate the ABI
make -j                                       # -> build/thruvm/bin/husky_guestbook_c.bin
```

### Deploy your own

```bash
cd program
thru program create <your-seed> ./build/thruvm/bin/husky_guestbook_c.bin \
  --abi guestbook.abi.yaml --fee-payer <your-key>

# derive a board account, make a state proof, create the board:
thru program derive-address <program> husky_board_main
thru program seed-to-hex husky_board_main
thru txn make-state-proof creating <board-account>
# create instruction = 00000000 0200 <seed-hex-32> <proof-size-le-u32> <proof-hex>
thru txn execute --fee 0 --compute-units 100000 --state-units 10 --memory-units 10 \
  --fee-payer <your-key> --readwrite-accounts <board-account> <program> <instruction-hex>
```

## Web app

`web/` is a static site — no build step, no dependencies. Serve it anywhere:

```bash
cd web && python3 -m http.server 8000   # then open http://localhost:8000
```

It reads Betanet directly from the browser. The public RPC
(`https://rpc.betanet.thru.org`) speaks native gRPC and gRPC-web+proto with
permissive CORS (Connect JSON returns 415), so `web/thru.js` hand-encodes the
two `thru.services.v1.QueryService` calls it needs — `GetHeight` and
`GetAccount` — and decodes the board, the husky counter, and the
`tardhus`/`husky` name-service records from raw account data. Thru addresses
are `ta` + base64url(pubkey ‖ checksum), checksum = sum of pubkey bytes mod 256.

Verify the live reads headlessly (same code path as the page):

```bash
node tools/verify-live.mjs
```

## Layout

```
program/   C program (examples/husky_guestbook.c/.h), ABI yaml, makefiles
web/       index.html + styles.css + thru.js (gRPC-web read client) + wallet.js (@thru/wallet signing)
tools/     verify-live.mjs headless live-data check
```

Based on the official Thru C SDK counter quickstart. Betanet is a test
network — tokens have no value.

## License

MIT — see [LICENSE](LICENSE).
