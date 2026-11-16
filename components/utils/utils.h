/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        utils.h
* @author      zyd
* @version     v1.0.0
* @date        2026-07-27
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __UTILTS_H
#define __UTILTS_H

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "esp_timer.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Hexadecimal character table decimal index to char */
static const char s_hex_chars[] = "0123456789ABCDEF";

/* Hexadecimal character table char index to decimal */
static const int8_t s_hex_table[256] = {
    ['0'] = 0,
    ['1'] = 1,
    ['2'] = 2,
    ['3'] = 3,
    ['4'] = 4,
    ['5'] = 5,
    ['6'] = 6,
    ['7'] = 7,
    ['8'] = 8,
    ['9'] = 9,
    ['A'] = 10,
    ['B'] = 11,
    ['C'] = 12,
    ['D'] = 13,
    ['E'] = 14,
    ['F'] = 15,
    ['a'] = 10,
    ['b'] = 11,
    ['c'] = 12,
    ['d'] = 13,
    ['e'] = 14,
    ['f'] = 15,
#ifdef __GNUC__
    /* GCC extension, range initializer, initializing other uninitialized indices to -1 */
    [0 ... 47] = -1,
    [58 ... 64] = -1,
    [71 ... 96] = -1,
    [103 ... 255] = -1,
#endif
};

/**
 * @brief Convert a 8-bit unsigned integer to a hexadecimal number string
 * @param[in] byte: 8-bit unsigned integer
 * @param[out] hex_str: Converted hexadecimal number string, must have at least 3 characters, including NULL termination
 * @retval
 * @note
 */
static inline void utils_uint8_to_hex_str(uint8_t byte, char* hex_str) {
    hex_str[0] = s_hex_chars[(byte >> 4) & 0x0F];
    hex_str[1] = s_hex_chars[byte & 0x0F];
    hex_str[2] = '\0';
}

/**
 * @brief Convert a hexadecimal character to 8-bit unsigned integer
 * @param[in] c: Hexadecimal character('0'-'9', 'A'-'F', 'a'-'f')
 * @retval 0-15 or -1(invalid character)
 * @note e.g. '0' -> 0, 'F' -> 15, 'a' -> 10, '?' -> -1
 */
static inline int utils_hex_char_to_uint8(char c) { return s_hex_table[(uint8_t)c]; }

/**
 * @brief Convert 2 hexadecimal characters to 8-bit unsigned integer, unsupports 0x/0X prefix, case-insensitive
 * @param[in] str: Hexadecimal string, must have at least 2 hexadecimal characters
 * @retval 0-255 or -1(invalid character)
 * @note e.g. '00' -> 0, '0f' -> 15, 'FF' -> 255, '2?' -> -1
 */
static inline int utils_hex_to_uint8(const char* hex_chars) {
    int h = utils_hex_char_to_uint8(hex_chars[0]);
    int l = utils_hex_char_to_uint8(hex_chars[1]);
    if (h < 0 || l < 0) return -1;
    return (h << 4) | l;
}

/**
 * @brief Convert 4 hexadecimal characters to 16-bit unsigned integer, unsupports 0x/0X prefix, case-insensitive
 * @param[in] str: Hexadecimal string, must have at least 4 hexadecimal characters
 * @param[out] decimal: Converted 16-bit unsigned integer(0-65535)
 * @retval 0: success, -1: error
 * @note e.g. '0000' -> 0, '00FF' -> 255, 'FFFF' -> 65535, '2?' -> -1
 */
static inline int utils_hex_to_uint16(const char* hex_chars, uint16_t* decimal) {
    int b0 = utils_hex_to_uint8(hex_chars);
    int b1 = utils_hex_to_uint8(hex_chars + 2);
    if (b0 < 0 || b1 < 0) return -1;
    *decimal = b0 << 8 | b1;
    return 0;
}

/**
 * @brief Convert 6 hexadecimal characters to 24-bit unsigned integer, unsupports 0x/0X prefix, case-insensitive
 * @param[in] str: Hexadecimal string, must have at least 6 hexadecimal characters
 * @param[out] decimal: Converted 24-bit unsigned integer(0-16777215)
 * @retval 0: success, -1: error
 * @note e.g. '000000' -> 0, '0000FF' -> 255, '00FFFF' -> 65535, 'FFFFFF' -> 16777215, '2?' -> -1
 */
static inline int utils_hex_to_uint24(const char* hex_chars, uint32_t* decimal) {
    int b0 = utils_hex_to_uint8(hex_chars);
    int b1 = utils_hex_to_uint8(hex_chars + 2);
    int b2 = utils_hex_to_uint8(hex_chars + 4);
    if (b0 < 0 || b1 < 0 || b2 < 0) return -1;
    *decimal = b0 << 16 | b1 << 8 | b2;
    return 0;
}

/**
 * @brief Convert 8 hexadecimal characters to 32-bit unsigned integer, unsupports 0x/0X prefix, case-insensitive
 * @param[in] str: Hexadecimal string, must have at least 8 hexadecimal characters
 * @param[out] decimal: Converted 32-bit unsigned integer(0-4294967295)
 * @retval 0: success, -1: error
 * @note e.g. '00000000' -> 0, '000000FF' -> 255, '0000FFFF' -> 65535, '00FFFFFF' -> 16777215, 'FFFFFFFF' -> 4294967295, '2?' -> -1
 */
static inline int utils_hex_to_uint32(const char* hex_chars, uint32_t* decimal) {
    int b0 = utils_hex_to_uint8(hex_chars);
    int b1 = utils_hex_to_uint8(hex_chars + 2);
    int b2 = utils_hex_to_uint8(hex_chars + 4);
    int b3 = utils_hex_to_uint8(hex_chars + 6);
    if (b0 < 0 || b1 < 0 || b2 < 0 || b3 < 0) return -1;
    *decimal = b0 << 24 | b1 << 16 | b2 << 8 | b3;
    return 0;
}

/**
 * @brief Convert 64-bit unsigned integer to byte sequence in big endian
 * @param[in] value: 64-bit unsigned integer to convert
 * @param[out] bytes: Pointer to buffer storing converted byte sequence, must have at least 8 bytes,
 *                    fill the first 8 bytes if greater than 8 bytes
 * @retval
 * @note
 */
static inline void utils_uint64_to_bytes_be(uint64_t value, uint8_t* bytes) {
    bytes[0] = (value >> 56) & 0xFF;
    bytes[1] = (value >> 48) & 0xFF;
    bytes[2] = (value >> 40) & 0xFF;
    bytes[3] = (value >> 32) & 0xFF;
    bytes[4] = (value >> 24) & 0xFF;
    bytes[5] = (value >> 16) & 0xFF;
    bytes[6] = (value >> 8) & 0xFF;
    bytes[7] = value & 0xFF;
}

/**
 * @brief Convert 64-bit unsigned integer to byte sequence in little endian
 * @param[in] value: 64-bit unsigned integer to convert
 * @param[out] bytes: Pointer to buffer storing converted byte sequence, must have at least 8 bytes,
 *                    fill the first 8 bytes if greater than 8 bytes
 * @retval
 * @note
 */
static inline void utils_uint64_to_bytes_le(uint64_t value, uint8_t* bytes) {
    bytes[0] = value & 0xFF;
    bytes[1] = (value >> 8) & 0xFF;
    bytes[2] = (value >> 16) & 0xFF;
    bytes[3] = (value >> 24) & 0xFF;
    bytes[4] = (value >> 32) & 0xFF;
    bytes[5] = (value >> 40) & 0xFF;
    bytes[6] = (value >> 48) & 0xFF;
    bytes[7] = (value >> 56) & 0xFF;
}

/**
 * @brief Convert 32-bit unsigned integer to byte sequence in big endian
 * @param[in] value: 32-bit unsigned integer to convert
 * @param[out] bytes: Pointer to buffer storing converted byte sequence, must have at least 4 bytes,
 *                    fill the first 4 bytes if greater than 4 bytes
 * @retval
 * @note
 */
static inline void utils_uint32_to_bytes_be(uint32_t value, uint8_t* bytes) {
    bytes[0] = (value >> 24) & 0xFF;
    bytes[1] = (value >> 16) & 0xFF;
    bytes[2] = (value >> 8) & 0xFF;
    bytes[3] = value & 0xFF;
}

/**
 * @brief Convert 32-bit unsigned integer to byte sequence in little endian
 * @param[in] value: 32-bit unsigned integer to convert
 * @param[out] bytes: Pointer to buffer storing converted byte sequence, must have at least 4 bytes,
 *                    fill the first 4 bytes if greater than 4 bytes
 * @retval
 * @note
 */
static inline void utils_uint32_to_bytes_le(uint32_t value, uint8_t* bytes) {
    bytes[0] = value & 0xFF;
    bytes[1] = (value >> 8) & 0xFF;
    bytes[2] = (value >> 16) & 0xFF;
    bytes[3] = (value >> 24) & 0xFF;
}

/**
 * @brief Convert 16-bit unsigned integer to byte sequence in big endian
 * @param[in] value: 16-bit unsigned integer to convert
 * @param[out] bytes: Pointer to buffer storing converted byte sequence, must have at least 2 bytes,
 *                    fill the first 2 bytes if greater than 2 bytes
 * @retval
 * @note
 */
static inline void utils_uint16_to_bytes_be(uint16_t value, uint8_t* bytes) {
    bytes[0] = (value >> 8) & 0xFF;
    bytes[1] = value & 0xFF;
}

/**
 * @brief Convert 16-bit unsigned integer to byte sequence in little endian
 * @param[in] value: 16-bit unsigned integer to convert
 * @param[out] bytes: Pointer to buffer storing converted byte sequence, must have at least 2 bytes,
 *                    fill the first 2 bytes if greater than 2 bytes
 * @retval
 * @note
 */
static inline void utils_uint16_to_bytes_le(uint16_t value, uint8_t* bytes) {
    bytes[0] = value & 0xFF;
    bytes[1] = (value >> 8) & 0xFF;
}

/* Get current time in microseconds */
int64_t utils_get_us(void);
/* Get current time in milliseconds */
uint32_t utils_get_ms(void);

/* Check if a string starts with a given prefix */
bool utils_str_starts_with(const char* str, const char* prefix);

/* Remove all kinds of spaces from the left side of the string */
char* utils_str_ltrim(char* str);

/* Remove all kinds of spaces from the right side of the string */
char* utils_str_rtrim(char* str);

/* Remove all kinds of spaces from the left and right side of the string */
char* utils_str_trim(char* str);

/* Convert hexadecimal number string to unsigned integer generally */
int utils_hex_str_to_uint32_general(const char* hex_str, uint32_t* decimal, bool strict_mode);

/* Convert hexadecimal number string to ASCII string */
int utils_hex_str_to_ascii(const char* hex_str, char* ascii_str, size_t ascii_str_size);

/* Convert hexadecimal number string to byte sequence */
size_t utils_hex_str_to_bytes(const char* hex_str, uint8_t* bytes, size_t bytes_size);

/* Convert unsigned integer to hexadecimal number string generally */
int utils_uint_to_hex_str_general(uint64_t value, char* hex_str, size_t hex_str_size, bool prefix, bool upper);

/* Convert unsigned integer to byte sequence generally */
int utils_uint_to_bytes_general(uint64_t value, uint8_t* bytes, size_t bytes_size, bool big_endian);

/* Convert byte sequence to unsigned integer */
int utils_bytes_to_uint(uint64_t* value, const uint8_t* bytes, size_t bytes_size, bool big_endian);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
