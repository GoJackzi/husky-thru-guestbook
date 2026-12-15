// Headless live check: hits the same gRPC-web endpoints the web page uses.
import { getHeight, getAccount, decodeBoard, decodeCounter, extractStrings, buildSignInstructionHex } from "../web/thru.js";

const BOARD = "taRCSO3RQ4gwOjVl5VCiH9ZvzFSzq00xz3-8Jf79C1ZsB1";
const COUNTER = "ta61Sanvhe2Wk0pMeCrG6ksjTr78RJEC5tSz2pkWdrmbFE";
const NAME = "ta4hPKDKtn9Tix31hIC8F6hDL1fB9DxLb5pGxOs1rKOGxV";

console.log("height:", await getHeight());
const board = await getAccount(BOARD);
console.log("board slot:", board.slot, "data bytes:", board.data.length);
console.log("board:", decodeBoard(board.data));
const counter = await getAccount(COUNTER);
console.log("counter:", decodeCounter(counter.data));
const name = await getAccount(NAME);
console.log("name strings:", extractStrings(name.data));
console.log("sign instr example:", buildSignInstructionHex("gm from husky - first to sign the board!"));
