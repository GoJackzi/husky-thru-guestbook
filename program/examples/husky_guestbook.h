#ifndef HUSKY_GUESTBOOK_H
#define HUSKY_GUESTBOOK_H

#include <thru-sdk/c/tn_sdk.h>

/* Error codes */
#define HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_DATA_SIZE (0x2000UL)
#define HUSKY_GUESTBOOK_ERR_INVALID_INSTRUCTION_TYPE      (0x2001UL)
#define HUSKY_GUESTBOOK_ERR_ACCOUNT_CREATE_FAILED         (0x2002UL)
#define HUSKY_GUESTBOOK_ERR_ACCOUNT_SET_WRITABLE_FAILED   (0x2003UL)
#define HUSKY_GUESTBOOK_ERR_ACCOUNT_RESIZE_FAILED         (0x2004UL)
#define HUSKY_GUESTBOOK_ERR_ACCOUNT_DATA_ACCESS_FAILED    (0x2005UL)
#define HUSKY_GUESTBOOK_ERR_INVALID_BOARD_ACCOUNT         (0x2006UL)
#define HUSKY_GUESTBOOK_ERR_MESSAGE_TOO_LONG              (0x2007UL)

/* Instruction types */
#define HUSKY_GUESTBOOK_INSTRUCTION_CREATE_BOARD (0U)
#define HUSKY_GUESTBOOK_INSTRUCTION_SIGN         (1U)

/* Max guestbook message length in bytes (UTF-8, not NUL-terminated). */
#define HUSKY_GUESTBOOK_MAX_MESSAGE_LEN (64U)

/* Create-board instruction arguments. A state proof follows dynamically. */
typedef struct __attribute__((packed)) {
    uint instruction_type;
    ushort account_index;
    uchar board_program_seed[TN_SEED_SIZE];
    uint proof_size;
    /* proof_data follows dynamically based on proof_size */
} husky_guestbook_create_args_t;

/* Sign instruction arguments. message_len message bytes follow. */
typedef struct __attribute__((packed)) {
    uint instruction_type;
    ushort account_index;
    uchar message_len;
    /* message bytes follow dynamically based on message_len */
} husky_guestbook_sign_args_t;

/* Account types: byte 0 of every account this program owns. */
#define HUSKY_GUESTBOOK_ACCOUNT_TYPE_BOARD_V1 ((uchar)1)

/* Guestbook board account data (138 bytes):
 *   account_type     u8    = 1
 *   sign_count       u64   total signatures
 *   creator_pubkey   32B   fee payer that created the board
 *   last_signer      32B   fee payer of the most recent sign (zero if none)
 *   last_message_len u8    length of last_message (0..64)
 *   last_message     64B   most recent message bytes, zero-padded
 */
typedef struct __attribute__((packed)) {
    uchar account_type;
    ulong sign_count;
    tn_pubkey_t creator_pubkey;
    tn_pubkey_t last_signer_pubkey;
    uchar last_message_len;
    uchar last_message[HUSKY_GUESTBOOK_MAX_MESSAGE_LEN];
} husky_guestbook_board_t;

#endif
