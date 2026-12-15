/* husky-guestbook - a public guestbook program for the Thru Betanet.
 * Anyone can create a board, and anyone can sign a board: each signature
 * bumps sign_count and records the signer's pubkey plus a short message
 * (up to 64 bytes) in the board account, so the latest entry is readable
 * straight from account data. Based on the official Thru C SDK counter
 * quickstart (thru.org/docs).
 */
#include <stddef.h>
#include <thru-sdk/c/tn_sdk.h>
#include <thru-sdk/c/tn_sdk_syscall.h>
#include "husky_guestbook.h"

static void handle_create_board(uchar const *instruction_data) {
    husky_guestbook_create_args_t const *args =
        (husky_guestbook_create_args_t const *)instruction_data;
    ushort account_idx = args->account_index;
    uchar const *proof_data = NULL;
    if (args->proof_size > 0) {
        proof_data = instruction_data + sizeof(husky_guestbook_create_args_t);
    }
    ulong result = tsys_account_create(account_idx, args->board_program_seed,
                                       proof_data, args->proof_size);
    if (result != TSDK_SUCCESS) {
        tsdk_revert(HUSKY_GUESTBOOK_ERR_ACCOUNT_CREATE_FAILED);
    }
    result = tsys_set_account_data_writable(account_idx);
    if (result != TSDK_SUCCESS) {
        tsdk_revert(HUSKY_GUESTBOOK_ERR_ACCOUNT_SET_WRITABLE_FAILED);
    }
    result = tsys_account_resize(account_idx, sizeof(husky_guestbook_board_t));
    if (result != TSDK_SUCCESS) {
        tsdk_revert(HUSKY_GUESTBOOK_ERR_ACCOUNT_RESIZE_FAILED);
    }
    void *account_data = tsdk_get_account_data_ptr(account_idx);
    if (account_data == NULL) {
        tsdk_revert(HUSKY_GUESTBOOK_ERR_ACCOUNT_DATA_ACCESS_FAILED);
    }
    husky_guestbook_board_t *board = (husky_guestbook_board_t *)account_data;
    board->account_type = HUSKY_GUESTBOOK_ACCOUNT_TYPE_BOARD_V1;
    board->sign_count = 0UL;
    tn_pubkey_t const *fee_payer = tsdk_txn_get_acct_addrs(tsdk_get_txn());
    memcpy(&board->creator_pubkey, fee_payer, sizeof(tn_pubkey_t));
    memset(&board->last_signer_pubkey, 0, sizeof(tn_pubkey_t));
    board->last_message_len = 0;
    memset(board->last_message, 0, HUSKY_GUESTBOOK_MAX_MESSAGE_LEN);
    tsdk_return(TSDK_SUCCESS);
}

static void handle_sign(uchar const *instruction_data) {
    husky_guestbook_sign_args_t const *args =
        (husky_guestbook_sign_args_t const *)instruction_data;
    ushort account_idx = args->account_index;
    void *account_data = tsdk_get_account_data_ptr(account_idx);
    if (account_data == NULL) {
        tsdk_revert(HUSKY_GUESTBOOK_ERR_ACCOUNT_DATA_ACCESS_FAILED);
    }
    tsdk_account_meta_t const *meta = tsdk_get_account_meta(account_idx);
    if (!tsdk_is_account_owned_by_current_program(account_idx) ||
        meta->data_sz != sizeof(husky_guestbook_board_t) ||
        ((uchar const *)account_data)[0] != HUSKY_GUESTBOOK_ACCOUNT_TYPE_BOARD_V1) {
        tsdk_revert(HUSKY_GUESTBOOK_ERR_INVALID_BOARD_ACCOUNT);
    }
    ulong result = tsys_set_account_data_writable(account_idx);
    if (result != TSDK_SUCCESS) {
        tsdk_revert(HUSKY_GUESTBOOK_ERR_ACCOUNT_SET_WRITABLE_FAILED);
    }
    husky_guestbook_board_t *board = (husky_guestbook_board_t *)account_data;
    board->sign_count++;
    tn_pubkey_t const *fee_payer = tsdk_txn_get_acct_addrs(tsdk_get_txn());
    memcpy(&board->last_signer_pubkey, fee_payer, sizeof(tn_pubkey_t));
    board->last_message_len = args->message_len;
    memset(board->last_message, 0, HUSKY_GUESTBOOK_MAX_MESSAGE_LEN);
    if (args->message_len > 0) {
        memcpy(board->last_message,
               instruction_data + sizeof(husky_guestbook_sign_args_t),
               args->message_len);
    }
    /* Emit the new sign_count so indexers can follow signatures. */
    tsys_emit_event((uchar const *)&board->sign_count, sizeof(ulong));
    tsdk_return(TSDK_SUCCESS);
}

TSDK_ENTRYPOINT_FN void start(void) {
    tsdk_txn_t const *txn = tsdk_get_txn();
    uchar const *instruction_data = tsdk_txn_get_instr_data(txn);
    ulong instruction_data_sz = tsdk_txn_get_instr_data_sz(txn);
    if (instruction_data_sz < sizeof(uint)) {
        tsdk_revert(HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_DATA_SIZE);
    }
    uint const *instruction_type = (uint const *)instruction_data;
    switch (*instruction_type) {
        case HUSKY_GUESTBOOK_INSTRUCTION_CREATE_BOARD: {
            if (instruction_data_sz < sizeof(husky_guestbook_create_args_t)) {
                tsdk_revert(HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            }
            husky_guestbook_create_args_t const *create_args =
                (husky_guestbook_create_args_t const *)instruction_data;
            ulong expected_size =
                sizeof(husky_guestbook_create_args_t) + create_args->proof_size;
            if (instruction_data_sz != expected_size) {
                tsdk_revert(HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            }
            handle_create_board(instruction_data);
            break;
        }
        case HUSKY_GUESTBOOK_INSTRUCTION_SIGN: {
            if (instruction_data_sz < sizeof(husky_guestbook_sign_args_t)) {
                tsdk_revert(HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            }
            husky_guestbook_sign_args_t const *sign_args =
                (husky_guestbook_sign_args_t const *)instruction_data;
            if (sign_args->message_len > HUSKY_GUESTBOOK_MAX_MESSAGE_LEN) {
                tsdk_revert(HUSKY_GUESTBOOK_ERR_MESSAGE_TOO_LONG);
            }
            ulong expected_size =
                sizeof(husky_guestbook_sign_args_t) + sign_args->message_len;
            if (instruction_data_sz != expected_size) {
                tsdk_revert(HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            }
            handle_sign(instruction_data);
            break;
        }
        default:
            tsdk_revert(HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_TYPE);
    }
    tsdk_revert(HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_TYPE);
}
