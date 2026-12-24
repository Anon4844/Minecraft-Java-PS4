/* Signature Ed25519 des mises à jour, variante PUBLIC. 1 : signature valable. */
#ifndef SIGNATURE_H
#define SIGNATURE_H
#include <stddef.h>
int signatureValable(const unsigned char cle[32], const void *message, size_t n, const unsigned char signature[64]);
#endif
