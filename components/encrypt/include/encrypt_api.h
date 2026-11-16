#ifndef __ENCRYPT_API_H
#define __ENCRYPT_API_H

#ifdef __cplusplus
extern "C" {
#endif

#define ENCRYPT_API

ENCRYPT_API unsigned char encrypt_api_init(const unsigned char *key);
ENCRYPT_API void encrypt_api_encrypt(const unsigned char *input, unsigned char *output);
ENCRYPT_API void encrypt_api_decrypt(const unsigned char *input, unsigned char *output);

#ifdef __cplusplus
}
#endif

#endif