/* Couche TLS de https.c pour la variante PUBLIC (Mbed TLS, pris sous GPL-2.0-or-later). Certificat, nom d'hôte et dates
 * vérifiés (VERIFY_REQUIRED, MBEDTLS_HAVE_TIME_DATE), SNI, TLS 1.2 au moins. Les délais sont ceux du socket. */
#include <mbedtls/error.h>
#include <mbedtls/ssl.h>
#include <psa/crypto.h>

int ps4Seed(unsigned char *out, unsigned int n);        /* hasard.c, pc.c sur PC */
psa_status_t mbedtls_psa_external_get_random(mbedtls_psa_external_random_context_t *x, uint8_t *o, size_t n, size_t *rendu) {
    (void)x;
    if(ps4Seed(o, n) != 0) return PSA_ERROR_INSUFFICIENT_ENTROPY;
    *rendu = n;
    return PSA_SUCCESS;
}
static int alea(void *x, unsigned char *o, size_t n) { (void)x; return ps4Seed(o, n) == 0 ? 0 : MBEDTLS_ERR_SSL_HW_ACCEL_FAILED; }

typedef struct { mbedtls_ssl_context s; int fd; } Tls;
static mbedtls_ssl_config reglages;
static mbedtls_x509_crt racines;

static int tlsInit(void) {
    if(psa_crypto_init() != PSA_SUCCESS) return -1;
    mbedtls_ssl_config_init(&reglages); mbedtls_x509_crt_init(&racines);
    if(mbedtls_ssl_config_defaults(&reglages, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT) != 0) return -1;
    mbedtls_ssl_conf_min_tls_version(&reglages, MBEDTLS_SSL_VERSION_TLS1_2);
    /* > 0 : quelques racines non comprises, ignorées */
    if(mbedtls_x509_crt_parse(&racines, (const unsigned char *)racines_pem, sizeof(racines_pem)) < 0 || racines.version == 0) return -2;
    mbedtls_ssl_conf_ca_chain(&reglages, &racines, NULL);
    mbedtls_ssl_conf_authmode(&reglages, MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_rng(&reglages, alea, NULL);
    return 0;
}
static int envoyer(void *q, const unsigned char *p, size_t n) {
    ssize_t k;
    do k = send(((Tls *)q)->fd, p, n, 0); while(k < 0 && errno == EINTR);
    return k < 0 ? MBEDTLS_ERR_SSL_INTERNAL_ERROR : (int)k;     /* délai dépassé compris : on abandonne */
}
static int recevoirTls(void *q, unsigned char *p, size_t n) {
    ssize_t k;
    do k = recv(((Tls *)q)->fd, p, n, 0); while(k < 0 && errno == EINTR);
    return k < 0 ? MBEDTLS_ERR_SSL_TIMEOUT : (int)k;
}
static void tlsLiberer(Tls *t) { mbedtls_ssl_free(&t->s); free(t); }
/* NULL : refusée, code dans *e et raison dans texte */
static Tls *tlsOuvrir(int fd, const char *hote, int *e, char *texte, int max) {
    Tls *t = calloc(1, sizeof(*t));
    int rc;
    *e = 0; texte[0] = 0;
    if(t == NULL) return NULL;
    t->fd = fd; mbedtls_ssl_init(&t->s);
    if((rc = mbedtls_ssl_setup(&t->s, &reglages)) == 0 && (rc = mbedtls_ssl_set_hostname(&t->s, hote)) == 0) {
        mbedtls_ssl_set_bio(&t->s, t, envoyer, recevoirTls, NULL);
        do rc = mbedtls_ssl_handshake(&t->s); while(rc == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE);
    }
    if(rc == 0 && mbedtls_ssl_get_verify_result(&t->s) == 0) return t;
    *e = rc; mbedtls_strerror(rc, texte, max);
    if(rc == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED) {       /* dire pourquoi : une horloge fausse, par exemple */
        mbedtls_x509_crt_verify_info(texte, max, "", mbedtls_ssl_get_verify_result(&t->s));
        texte[strcspn(texte, "\n")] = 0;
    }
    tlsLiberer(t);
    return NULL;
}
static int tlsLire(Tls *t, void *p, int n) {
    int rc;
    do rc = mbedtls_ssl_read(&t->s, p, n);
    while(rc == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE || rc == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET);
    return rc;
}
static int tlsEcrire(Tls *t, const char *p, int n) {
    int fait = 0, rc;
    while(fait < n) {
        rc = mbedtls_ssl_write(&t->s, (const unsigned char *)p + fait, n - fait);
        if(rc == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
        if(rc <= 0) return -1;
        fait += rc;
    }
    return fait;
}
