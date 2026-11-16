/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        utils.c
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

#include "utils.h"

/**
 * @brief Get current time in microseconds
 * @param
 * @retval Time in microseconds
 * @note
 */
int64_t utils_get_us(void) { return esp_timer_get_time(); }

/**
 * @brief Get current time in milliseconds
 * @param
 * @retval Time in milliseconds
 * @note
 */
uint32_t utils_get_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000.0); }

/**
 * @brief Check if a string starts with a given prefix
 * @param[in] str: String to check
 * @param[in] prefix: Prefix to check against
 * @retval true if the string starts with the prefix, false otherwise
 * @note
 */
bool utils_str_starts_with(const char* str, const char* prefix) {
    if (str == NULL || prefix == NULL) {
        return false;
    }
    return strstr(str, prefix) == str;
}

/**
 * @brief Remove all kinds of spaces from the left side of the string
 * @param[inout] str: Pointer to the string buffer, must include NULL termination
 * @retval Trimed string (its place same as the 'str')
 * @note This will modify the original string.
 * ```
 * The kind of spaces:
 * ' '     (0x20)    space (SPC)
 * '\t'    (0x09)    horizontal tab (TAB)
 * '\n'    (0x0a)    newline (LF)
 * '\v'    (0x0b)    vertical tab (VT)
 * '\f'    (0x0c)    feed (FF)
 * '\r'    (0x0d)    carriage return (CR)
 * ```
 */
char* utils_str_ltrim(char* str) {
    if (str == NULL || *str == '\0') {
        return str;
    }

    char* start = str;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }

    if (*start == '\0') {
        *str = '\0';
        return str;
    }

    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }

    return str;
}

/**
 * @brief Remove all kinds of spaces from the right side of the string
 * @param[inout] str: Pointer to the string buffer, must include NULL termination
 * @retval Trimed string (its place same as the 'str')
 * @note This will modify the original string.
 * ```
 * The kind of spaces:
 * ' '     (0x20)    space (SPC)
 * '\t'    (0x09)    horizontal tab (TAB)
 * '\n'    (0x0a)    newline (LF)
 * '\v'    (0x0b)    vertical tab (VT)
 * '\f'    (0x0c)    feed (FF)
 * '\r'    (0x0d)    carriage return (CR)
 * ```
 */
char* utils_str_rtrim(char* str) {
    if (str == NULL || *str == '\0') {
        return str;
    }

    char* end = str + strlen(str) - 1;
    while (end >= str && isspace((unsigned char)*end)) {
        end--;
    }

    *(end + 1) = '\0';

    return str;
}

/**
 * @brief Remove all kinds of spaces from the left and right side of the string
 * @param[inout] str: Pointer to the string buffer, must include NULL termination
 * @retval Trimed string (its place same as the 'str')
 * @note This will modify the original string.
 * ```
 * The kind of spaces:
 * ' '     (0x20)    space (SPC)
 * '\t'    (0x09)    horizontal tab (TAB)
 * '\n'    (0x0a)    newline (LF)
 * '\v'    (0x0b)    vertical tab (VT)
 * '\f'    (0x0c)    feed (FF)
 * '\r'    (0x0d)    carriage return (CR)
 * ```
 */
char* utils_str_trim(char* str) {
    if (str == NULL || *str == '\0') {
        return str;
    }

    /* Trim left side */
    char* start = str;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }

    if (*start == '\0') {
        *str = '\0';
        return str;
    }

    /* Trim right side */
    char* end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) {
        end--;
    }

    if (start != str) {
        memmove(str, start, end - start + 1);
    }
    str[end - start + 1] = '\0';

    return str;
}

/**
 * @brief Convert hexadecimal number string to unsigned integer generally
 * @param[in] hex_str: Pointer to the Hexadecimal number string, must include NULL termination,
 *                     supports 0x/0X prefix, case-insensitive
 * @param[out] decimal: Pointer to the data storing converted unsigned integer
 * @param[in] strict_mode: If true, only leading and trailing spaces are allowed
 * @retval 0: success, -1: error
 * @note e.g.
 * ```
 * "F12\0" -> 3858
 * "  0XF12  \0" -> 3858    (strict_mode)
 * "  0xf12?ds  \0" -> 3858 (not strict mode)
 * ```
 */
int utils_hex_str_to_uint32_general(const char* hex_str, uint32_t* decimal, bool strict_mode) {
    if (hex_str == NULL || decimal == NULL) {
        return -1;
    }

    /* Skip leading spaces */
    while (*hex_str && isspace((unsigned char)*hex_str)) {
        hex_str++;
    }

    if (*hex_str == '\0') {
        return -1;
    }

    char* endptr;
    errno = 0;
    unsigned long val = strtoul(hex_str, &endptr, 16);

    /* Check error */
    if (errno == ERANGE || val > UINT32_MAX) {
        return -1;
    }

    /* Check if there is a valid number */
    if (endptr == hex_str) {
        return -1;
    }

    /* In strict mode, only trailing spaces are allowed */
    if (strict_mode) {
        while (*endptr) {
            if (!isspace((unsigned char)*endptr)) {
                return -1;
            }
            endptr++;
        }
    }

    *decimal = (uint32_t)val;
    return 0;
}

/**
 * @brief Convert hexadecimal number string to ASCII string
 * @param[in] hex_str: Pointer to the Hexadecimal number string, must include NULL termination
 * @param[out] ascii_str: Buffer to store converted ASCII string
 * @param[in] ascii_str_size: Size of the ASCII string buffer include NULL termination
 * @retval Size of the converted ASCII string exclude NULL termination, -1 means error
 * @note e.g. "48656C6C6f\0" -> "Hello\0", return 5
 */
int utils_hex_str_to_ascii(const char* hex_str, char* ascii_str, size_t ascii_str_size) {
    if (hex_str == NULL || ascii_str == NULL || ascii_str_size == 0) {
        return -1;
    }

    size_t hex_str_len = strlen(hex_str);
    if (hex_str_len % 2 != 0) {
        return -1;
    }

    size_t ascii_str_len = hex_str_len / 2;
    if (ascii_str_len + 1 > ascii_str_size) {
        return -1;
    }

    for (size_t i = 0; i < ascii_str_len; i++) {
        int val = utils_hex_to_uint8(&hex_str[i * 2]);
        if (val < 0) {
            return -1;
        }

        ascii_str[i] = (char)val;
    }

    ascii_str[ascii_str_len] = '\0';
    return ascii_str_len;
}

/**
 * @brief Convert hexadecimal number string to byte sequence
 * @param[in] hex_str: Pointer to the Hexadecimal number string, must include NULL termination,
 *                     supports 0x/0X prefix, case-insensitive, auto skip leading spaces
 * @param[out] bytes: Pointer to buffer storing converted byte sequence
 * @param[in] bytes_size: Size of the byte sequence buffer
 * @retval Size of the converted bytes successfully
 * @note e.g.
 * ```
 * "Fg2\0" -> [], return 0
 * "f12\0" -> [0xF1], return 1
 * "  0XF121  \0" -> [0xF1, 0x21], return 2
 * "  0xf12135?ds  \0" -> [0xF1, 0x21, 0x35], return 3 if bytes_size >= 3
 * "  0xf12135?ds  \0" -> [0xF1, 0x21], return 2 if bytes_size = 2
 * ```
 */
size_t utils_hex_str_to_bytes(const char* hex_str, uint8_t* bytes, size_t bytes_size) {
    if (hex_str == NULL || bytes == NULL || bytes_size == 0) {
        return 0;
    }

    /* Skip leading spaces */
    while (*hex_str && isspace((unsigned char)*hex_str)) {
        hex_str++;
    }

    /* Skip 0x/0X prefix */
    if (hex_str[0] == '0' && (hex_str[1] == 'x' || hex_str[1] == 'X')) {
        hex_str += 2;
    }

    size_t count = 0;

    while (*hex_str && *(hex_str + 1) && count < bytes_size) {
        int val = utils_hex_to_uint8(hex_str);
        if (val >= 0) {
            bytes[count++] = (uint8_t)val;
        } else {
            break;
        }
        hex_str += 2;
    }

    return count;
}

/**
 * @brief Convert unsigned integer to hexadecimal number string generally
 * @param[in] value: Unsigned integer value to convert
 * @param[out] hex_str: Pointer to buffer storing converted Hexadecimal number string, must include NULL termination,
 * @param[in] hex_str_size: Size of the Hexadecimal number string buffer
 * @param[in] prefix: Set true to out 0x prefix
 * @param[in] upper: Set true to out upper case
 * @retval Size of the converted chars successfully, -1: error
 * @note Converted result will auto match 2/4/8 bytes width integer value, e.g.
 * ```
 * 15 -> 0x0F(0x0f/0F/0f)
 * 255 -> 0xFF(0xff/FF/ff)
 * 4095 -> 0x0FFF(0x0fff/0FFF/0fff)
 * 65535 -> 0xFFFF(0xffff/FFFF/ffff)
 * etc.
 * ```
 */
int utils_uint_to_hex_str_general(uint64_t value, char* hex_str, size_t hex_str_size, bool prefix, bool upper) {
    if (hex_str == NULL || hex_str_size == 0) {
        return -1;
    }

    /* Get width of the value */
    int width;
    if (value <= 0xFF) {
        width = 2;
    } else if (value <= 0xFFFF) {
        width = 4;
    } else {
        width = 8;
    }

    int len = width + (prefix ? 2 : 0);
    if (len >= (int)hex_str_size) {
        return -1;
    }

    /* Get length of the converted string */
    len = snprintf(NULL, 0, "%s%0*llX", prefix ? "0x" : "", width, value);
    if (len >= (int)hex_str_size) {
        return -1;
    }

    /* Convert to hexadecimal string*/
    if (upper) {
        len = snprintf(hex_str, hex_str_size, "%s%0*llX", prefix ? "0x" : "", width, value);
    } else {
        len = snprintf(hex_str, hex_str_size, "%s%0*llx", prefix ? "0x" : "", width, value);
    }

    if (len <= 0) {
        return -1;
    }

    return len;
}

/**
 * @brief Convert unsigned integer to byte sequence generally
 * @param[in] value: Unsigned integer value to convert
 * @param[out] bytes: Pointer to buffer storing converted byte sequence
 * @param[in] bytes_size: Size of the byte sequence buffer(1-8 bytes)
 * @param[in] big_endian: true: BE, false: LE
 * @retval 0: success, -1: error
 * @note
 */
int utils_uint_to_bytes_general(uint64_t value, uint8_t* bytes, size_t bytes_size, bool big_endian) {
    if (bytes == NULL || bytes_size == 0 || bytes_size > 8) {
        return -1;
    }

    if (big_endian) {
        for (int i = bytes_size - 1; i >= 0; i--) {
            bytes[i] = (uint8_t)(value & 0xFF);
            value >>= 8;
        }
    } else {
        for (int i = 0; i < bytes_size; i++) {
            bytes[i] = (uint8_t)(value & 0xFF);
            value >>= 8;
        }
    }
    return 0;
}

/**
 * @brief Convert byte sequence to unsigned integer
 * @param[out] value: Pointer to the value storing converted unsigned integer
 * @param[in] bytes: pointer to byte sequence buffer
 * @param[in] bytes_size: Size of the byte sequence buffer(1-8 bytes)
 * @param[in] big_endian: true: BE, false: LE
 * @retval 0: success, -1: error
 * @note The out value must have enough bytes
 */
int utils_bytes_to_uint(uint64_t* value, const uint8_t* bytes, size_t bytes_size, bool big_endian) {
    if (value == NULL || bytes == NULL || bytes_size == 0 || bytes_size > 8) {
        return -1;
    }

    uint64_t val = 0;

    if (big_endian) {
        for (int i = 0; i < bytes_size; i++) {
            val = (val << 8) | bytes[i];
        }
    } else {
        for (int i = bytes_size - 1; i >= 0; i--) {
            val = (val << 8) | bytes[i];
        }
    }

    *value = val;
    return 0;
}

/****************EOF****************/
