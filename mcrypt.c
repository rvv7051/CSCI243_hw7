/**
 * @file mcrypt.c
 * @brief Main program for encrypting/decrypting files using KStream.
 *
 * usage: mcrypt key-file in-file [ out-file | - ]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "KStream.h"

static void print_usage(void) {
    fprintf(stderr, "usage: mcrypt key-file in-file [ out-file | - ]\n");
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        print_usage();
        return EXIT_FAILURE;
    }

    const char *key_name = argv[1];
    const char *in_name  = argv[2];
    const char *out_name = argv[3];

    /* ---- Open and read key file ---- */
    FILE *keyfile = fopen(key_name, "rb");
    if (keyfile == NULL) {
        fprintf(stderr, "mcrypt: cannot open key file '%s'\n", key_name);
        return EXIT_FAILURE;
    }

    unsigned long key = 0;
    size_t key_read = fread(&key, sizeof(unsigned long), 1, keyfile);
    if (key_read != 1) {
        fprintf(stderr, "mcrypt: failed to read key from '%s'\n", key_name);
        fclose(keyfile);
        return EXIT_FAILURE;
    }
    fclose(keyfile);

    /* ---- Create KStream instance ---- */
    KStream *ks = ks_create(key);
    if (ks == NULL) {
        fprintf(stderr, "mcrypt: failed to create keystream\n");
        return EXIT_FAILURE;
    }

    /* ---- Open input file ---- */
    FILE *infile = fopen(in_name, "rb");
    if (infile == NULL) {
        fprintf(stderr, "mcrypt: cannot open input file '%s'\n", in_name);
        ks_destroy(ks);
        return EXIT_FAILURE;
    }

    /* ---- Determine output destination ---- */
    int to_stdout = (strcmp(out_name, "-") == 0);
    FILE *outfile = NULL;

    if (!to_stdout) {
        outfile = fopen(out_name, "wb");
        if (outfile == NULL) {
            fprintf(stderr, "mcrypt: cannot open output file '%s'\n", out_name);
            fclose(infile);
            ks_destroy(ks);
            return EXIT_FAILURE;
        }
    }

    /* ---- Process input in chunks ---- */
    byte inbuf[4096];
    byte outbuf[4096];
    size_t nread;

    while ((nread = fread(inbuf, 1, sizeof(inbuf), infile)) > 0) {
        ks_translate(ks, inbuf, outbuf, nread);

                if (to_stdout) {
            /* Write to stdout: printable ASCII bytes as chars, others as hex. */
            size_t i;
            for (i = 0; i < nread; i++) {
                unsigned char c = outbuf[i];
                /* ASCII printable range: 0x20 (' ') to 0x7E ('~') */
                if (c >= 0x20 && c <= 0x7E) {
                    putchar((int)c);
                } else {
                    printf("%02x", c);
                }
            }
        } else {
            /* Write raw binary bytes to the output file. */
            size_t nwritten = fwrite(outbuf, 1, nread, outfile);
            if (nwritten != nread) {
                fprintf(stderr, "mcrypt: write error to '%s'\n", out_name);
                fclose(infile);
                fclose(outfile);
                ks_destroy(ks);
                return EXIT_FAILURE;
            }
        }

    }

    /* Check for read error (not just EOF). */
    if (ferror(infile)) {
        fprintf(stderr, "mcrypt: read error from '%s'\n", in_name);
        if (!to_stdout && outfile != NULL) {
            fclose(outfile);
        }
        fclose(infile);
        ks_destroy(ks);
        return EXIT_FAILURE;
    }

    /* ---- Clean up ---- */
    if (!to_stdout && outfile != NULL) {
        fclose(outfile);
    }
    fclose(infile);
    ks_destroy(ks);

    return EXIT_SUCCESS;
}
