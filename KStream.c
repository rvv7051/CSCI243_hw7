/**
 * @file KStream.c
 * @brief Implementation of the KStream stream cipher ADT.
 */

#include <stdlib.h>
#include <assert.h>
#include "KStream.h"

/* Internal representation of the KStream ADT. */
struct kstream {
    byte key[8];   /* 8-byte key derived from the unsigned long */
    int  keylen;   /* length of key[]; always 8 */
    byte S[256];   /* state array */
    int  i;        /* index i */
    int  j;        /* index j */
};

/* ---- Private helper function prototypes (module scope only) ---- */
static void ks_init(KStream *ks);
static void ks_prime(KStream *ks);
static byte ks_next_byte(KStream *ks);
static void swap_bytes(byte *a, byte *b);

/* ---- Private helpers ---- */

/**
 * @brief Swap the contents of two bytes.
 *
 * @param a pointer to first byte
 * @param b pointer to second byte
 */
static void swap_bytes(byte *a, byte *b) {
    byte tmp = *a;
    *a = *b;
    *b = tmp;
}

/**
 * @brief Initialize the S array using the key (RC4-style KSA).
 *
 * This performs the "key scheduling" step:
 *  - S[i] = i for i in [0, 255]
 *  - then permute S based on the key bytes.
 *
 * @param ks KStream instance to initialize (must not be NULL).
 */
static void ks_init(KStream *ks) {
    assert(ks != NULL);

    int i;
    int j = 0;

    /* Initialize S to identity permutation. */
    for (i = 0; i < 256; i++) {
        ks->S[i] = (byte)i;
    }

    /* Key scheduling algorithm. */
    for (i = 0; i < 256; i++) {
        /* j = (j + S[i] + key[i mod keylen]) mod 256 */
        j = (j + ks->S[i] + ks->key[i % ks->keylen]) % 256;
        swap_bytes(&ks->S[i], &ks->S[j]);
    }

    /* PRGA indices start at 0. */
    ks->i = 0;
    ks->j = 0;
}

/**
 * @brief Prime the keystream by discarding the first 1024 bytes.
 *
 * Some stream ciphers have weak initial output. To mitigate this,
 * we generate and throw away the first 1024 bytes.
 *
 * @param ks KStream instance (must not be NULL).
 */
static void ks_prime(KStream *ks) {
    assert(ks != NULL);

    int n;
    for (n = 0; n < 1024; n++) {
        (void)ks_next_byte(ks);
    }
}

/**
 * @brief Generate the next byte of keystream (RC4-style PRGA).
 *
 * Performs:
 *   i = (i + 1) mod 256
 *   j = (j + S[i]) mod 256
 *   swap(S[i], S[j])
 *   B = S[(S[i] + S[j]) mod 256]
 *
 * @param ks KStream instance (must not be NULL).
 * @return Next keystream byte.
 */
static byte ks_next_byte(KStream *ks) {
    assert(ks != NULL);

    ks->i = (ks->i + 1) % 256;
    ks->j = (ks->j + ks->S[ks->i]) % 256;

    swap_bytes(&ks->S[ks->i], &ks->S[ks->j]);

    int idx = (ks->S[ks->i] + ks->S[ks->j]) % 256;
    return ks->S[idx];
}

/* ---- Public interface implementations ---- */

KStream *ks_create(unsigned long key) {
    KStream *ks = (KStream *)malloc(sizeof(KStream));
    if (ks == NULL) {
        return NULL;
    }

    /* Interpret the 8 bytes of the unsigned long as our key bytes.
     * This is consistent with the spec: the key file stores a 64-bit
     * unsigned integer in binary form.
     */
    byte *key_bytes = (byte *)&key;
    int i;
    for (i = 0; i < 8; i++) {
        ks->key[i] = key_bytes[i];
    }
    ks->keylen = 8;

    /* Initialize and prime the keystream. */
    ks_init(ks);
    ks_prime(ks);

    return ks;
}

void ks_destroy(KStream *ks) {
    if (ks != NULL) {
        free(ks);
    }
}

void ks_translate(KStream *ks, const byte *in, byte *out, size_t n) {
    assert(ks != NULL);
    assert(in != NULL);
    assert(out != NULL);

    size_t idx;
    for (idx = 0; idx < n; idx++) {
        byte k = ks_next_byte(ks);
        out[idx] = (byte)(in[idx] ^ k);
    }
}
