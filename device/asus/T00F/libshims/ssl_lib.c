#include <openssl/ssl.h>
#include <stdint.h>

/* Legacy OpenSSL SSL_CTRL_* constants replaced by functions in BoringSSL. */
#define LEGACY_SSL_CTRL_OPTIONS        32
#define LEGACY_SSL_CTRL_MODE           33
#define LEGACY_SSL_CTRL_GET_READ_AHEAD 40
#define LEGACY_SSL_CTRL_SET_READ_AHEAD 41
#define LEGACY_SSL_CTRL_CLEAR_OPTIONS  77

long SSL_CTX_ctrl(SSL_CTX *ctx, int cmd, long larg, void *parg) {
  (void)parg;
  if (!ctx) {
    return 0;
  }
  switch (cmd) {
    case LEGACY_SSL_CTRL_OPTIONS:
      return larg ? (long)SSL_CTX_set_options(ctx, (uint32_t)larg)
                  : (long)SSL_CTX_get_options(ctx);
    case LEGACY_SSL_CTRL_MODE:
      return larg ? (long)SSL_CTX_set_mode(ctx, (uint32_t)larg)
                  : (long)SSL_CTX_get_mode(ctx);
    case LEGACY_SSL_CTRL_GET_READ_AHEAD:
      return (long)SSL_CTX_get_read_ahead(ctx);
    case LEGACY_SSL_CTRL_SET_READ_AHEAD:
      return (long)SSL_CTX_set_read_ahead(ctx, (int)larg);
    case LEGACY_SSL_CTRL_CLEAR_OPTIONS:
      return (long)SSL_CTX_clear_options(ctx, (uint32_t)larg);
    default:
      return 0;
  }
}

/* Removed in BoringSSL; redirect legacy Broadcom gpsd client requests to TLS. */
const SSL_METHOD *SSLv3_client_method(void) {
  return TLS_client_method();
}
