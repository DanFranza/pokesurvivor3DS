# Upstream mbedTLS for the PokéSurvivor account client

Source: https://github.com/Mbed-TLS/mbedtls/tree/v3.6.6

Pinned upstream revision: `0bebf8b8c7f07abe3571ded48a11aa907a1ffb20`.

The upstream `include/`, `library/` C/header files and `LICENSE` are bundled.
The crypto and TLS implementations are not modified. Unused programs, test
frameworks and optional third-party drivers are not included. Each retrieved
file's Git blob ID was checked against the pinned upstream tree.

The application configuration is `../../include/account_tls_config.h` and
the build entry point is `../../tools/build_account_tls.py`. This configuration
uses TLS 1.2, ECDHE, AES-GCM/ChaCha20-Poly1305, RSA/ECDSA certificates, SNI and
mandatory peer/hostname verification. Legacy 3DS HTTP/SSL protocol support is
not used. The console SSL service only supplies hardware random data, whose
failure is checked before it can seed mbedTLS.

Copyright and licensing are retained in each upstream file and in `LICENSE`.
