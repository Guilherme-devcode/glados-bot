# Licenças: frente A

| Item | Uso | Licença | Conferida em |
|---|---|---|---|
| Raízes da Mozilla via `certifi` 2026.10.18 (PyPI) | `data/cert/x509_crt_bundle` (nomes e chaves públicas extraídos) | MPL-2.0 | METADATA e LICENSE do wheel |
| Mbed TLS 2.28 (`libmbedtls-dev`) | só no teste de PC `tests/host/tls_test.cpp`; no robô já vem no core | Apache-2.0 (ou GPL-2+) | copyright do pacote Debian |

`tools/gen_cert_bundle.py` foi escrito do zero (não copia o `gen_crt_bundle.py` do ESP-IDF);
só o formato do arquivo é o mesmo. wheel do certifi: sha256
`73191c47aaa79da394e8fee2dbc2ec827432cab56311122c9e47abf79e390f62`;
bundle gerado: `3e3eeb94c14cbc03da49f8a20bd85d7e7e2c3f6c742e3379d32dae5e8f6e7cda`.
