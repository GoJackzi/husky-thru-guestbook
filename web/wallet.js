// Thru wallet signing via the official @thru/wallet BrowserSDK.
//
// Package: @thru/wallet@0.5.6 (npm maintainer thru-core, repo
// github.com/Unto-Labs/thru) — same version as the thru CLI used to deploy
// this program. Loaded as a pinned-version ESM module from esm.sh only when
// the visitor taps "Connect wallet", so the read-only page stays
// dependency-free. The wallet itself runs in Thru's hosted iframe
// (https://app.tid.sh/embedded, per thru.org docs); this page never sees
// keys or passkeys. The wallet builds + signs the transaction and returns
// raw signed bytes, which we submit through its RPC client.

const WALLET_SDK_URL = "https://esm.sh/@thru/wallet@0.5.6";
const IFRAME_URL = "https://app.tid.sh/embedded";
const RPC_URL = "https://rpc.betanet.thru.org";

let wallet = null;
let connectedAddress = null;

export function bytesToBase64(bytes) {
  let binary = "";
  for (let i = 0; i < bytes.length; i++) binary += String.fromCharCode(bytes[i]);
  return btoa(binary);
}

export function base64ToBytes(value) {
  const binary = atob(value);
  const bytes = new Uint8Array(binary.length);
  for (let i = 0; i < binary.length; i++) bytes[i] = binary.charCodeAt(i);
  return bytes;
}

export function getConnectedAddress() {
  return connectedAddress;
}

/** Load the SDK, open the wallet iframe, and run the connect flow. */
export async function connectWallet() {
  if (!wallet) {
    const { BrowserSDK } = await import(WALLET_SDK_URL);
    wallet = new BrowserSDK({ iframeUrl: IFRAME_URL, rpcUrl: RPC_URL });
    await wallet.initialize();
    wallet.on("disconnect", () => { connectedAddress = null; });
    wallet.on("accountChanged", ({ accounts }) => {
      connectedAddress = accounts?.[0]?.address ?? connectedAddress;
    });
  }
  const result = await wallet.connect({
    metadata: {
      appId: window.location.origin,
      appName: "Husky Guestbook",
      appUrl: window.location.origin,
    },
  });
  connectedAddress = result.accounts[0].address;
  return connectedAddress;
}

export async function disconnectWallet() {
  if (wallet) await wallet.disconnect();
  connectedAddress = null;
}

/**
 * Ask the wallet to sign a guestbook `sign` instruction, then submit the
 * signed transaction. Returns the transaction signature string.
 * Account ordering [fee payer, program, board] matches the CLI flow, so the
 * instruction's embedded board account index (2) stays correct.
 */
export async function signAndSubmit({ programAddress, boardAddress, instructionBytes }) {
  if (!wallet || !connectedAddress) throw new Error("wallet not connected");
  const signedBase64 = await wallet.signTransaction({
    walletAddress: connectedAddress,
    programAddress,
    instructionData: bytesToBase64(instructionBytes),
    readWriteAddresses: [boardAddress],
    readOnlyAddresses: [],
    review: {
      appName: "Husky Guestbook",
      programAddress,
      instruction: "Sign guestbook",
    },
  });
  const thru = wallet.getThru();
  const signature = await thru.transactions.send(base64ToBytes(signedBase64));
  return typeof signature === "string" ? signature : String(signature?.signature ?? signature);
}
