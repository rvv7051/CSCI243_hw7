/**
 * @file KStream.h
 * @brief Public interface for the KStream stream cipher ADT.
 */

#ifndef KSTREAM_H
#define KSTREAM_H

#include <stddef.h>  /* for size_t */

/* Byte type for binary data (not necessarily ASCII). */
typedef unsigned char byte;

/* Opaque KStream type; defined privately in KStream.c. */
typedef struct kstream KStream;

/**
 * @brief Create and initialize a KStream instance from a key.
 *
 * The client reads an unsigned long key value from the key file
 * and passes it here. The 8 bytes of that key are used to seed the
 * internal state, and the keystream is then primed by discarding
 * the first 1024 bytes.
 *
 * @param key  64-bit key value (8 bytes) used to initialize the stream.
 * @return Pointer to a new KStream instance, or NULL on allocation failure.
 */
KStream *ks_create(unsigned long key);

/**
 * @brief Destroy a KStream instance and free its memory.
 *
 * @param ks  KStream instance to destroy; may be NULL (no effect).
 */
void ks_destroy(KStream *ks);

/**
 * @brief Translate a block of data (encrypt or decrypt).
 *
 * The client provides both input and output buffers of length n.
 * Each byte in 'in' is XORed with the next keystream byte and stored
 * in 'out'. Because XOR is symmetric, using the same key on ciphertext
 * returns the original plaintext.
 *
 * @param ks   KStream instance (must not be NULL).
 * @param in   Input buffer of n bytes (plaintext or ciphertext).
 * @param out  Output buffer of at least n bytes for translated data.
 * @param n    Number of bytes to translate.
 */
void ks_translate(KStream *ks, const byte *in, byte *out, size_t n);

#endif /* KSTREAM_H */

