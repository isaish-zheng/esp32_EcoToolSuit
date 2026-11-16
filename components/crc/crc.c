/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        crc.c
* @author      zyd
* @version     v1.0.0
* @date        2026-07-30
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "crc.h"

/* CRC Check Configuration Set */
static crc_config_t s_configs[] = {
    /* method  widthBits  inReverse  outReverse  Polynomial  initValue  resXor */
    {CRC4_ITU, 4, true, true, 0x03, 0x00, 0x00},
    {CRC5_EPC, 5, false, false, 0x09, 0x09, 0x00},
    {CRC5_ITU, 5, true, true, 0x15, 0x00, 0x00},
    {CRC5_USB, 5, true, true, 0x05, 0x1F, 0x1F},
    {CRC6_ITU, 6, true, true, 0x03, 0x00, 0x00},
    {CRC7_MMC, 7, false, false, 0x09, 0x00, 0x00},
    {CRC8, 8, false, false, 0x07, 0x00, 0x00},
    {CRC8_ITU, 8, false, false, 0x07, 0x00, 0x55},
    {CRC8_ROHC, 8, true, true, 0x07, 0xFF, 0x00},
    {CRC8_MAXIM, 8, true, true, 0x31, 0x00, 0x00},
    {CRC16_IBM, 16, true, true, 0x8005, 0x0000, 0x0000},
    {CRC16_MAXIM, 16, true, true, 0x8005, 0x0000, 0xFFFF},
    {CRC16_USB, 16, true, true, 0x8005, 0xFFFF, 0xFFFF},
    {CRC16_MODBUS, 16, true, true, 0x8005, 0xFFFF, 0x0000},
    {CRC16_CCITT, 16, true, true, 0x1021, 0x0000, 0x0000},
    {CRC16_CCITT_FALSE, 16, false, false, 0x1021, 0xFFFF, 0x0000},
    {CRC16_X25, 16, true, true, 0x1021, 0xFFFF, 0xFFFF},
    {CRC16_XMODEM, 16, false, false, 0x1021, 0x0000, 0x0000},
    {CRC16_DNP, 16, true, true, 0x3D65, 0x0000, 0xFFFF},
    {CRC32, 32, true, true, 0x04C11DB7, 0xFFFFFFFF, 0xFFFFFFFF},
    {CRC32_MPEG2, 32, false, false, 0x04C11DB7, 0xFFFFFFFF, 0x00000000},
    {CRC32_BZIP2, 32, false, false, 0x04C11DB7, 0xFFFFFFFF, 0xFFFFFFFF},
    {CRC_CUSTOM, 32, false, false, 0x04C11DB7, 0xFFFFFFFF, 0xFFFFFFFF}
};

/**
 * @brief Reverse the bits of the data
 * @param[in] in_buf: Pointer to input data(litte-endian)
 * @param[in] bit_length: Bit length of input data
 * @param[out] out_buf: Pointer to output data
 * @retval
 * @note Supports reversing data of 32 bits or less
 */
static void _inv_data_bit(const uint8_t* in_buf, uint8_t bit_length, uint8_t* out_buf) {
    uint8_t i;
    uint32_t in_tmpt = 0;
    uint32_t out_tmpt = 0;

    if (NULL == out_buf || NULL == in_buf || 32 < bit_length) {
        return;
    }

    /* Convert bytes, e.g. in_buf = {0x12, 0x34, 0x56, 0x78}, in_tmpt = 0x78563412 */
    for (i = 0; i < bit_length / 8; i++) {
        in_tmpt |= (in_buf[i] << (i * 8));
    }

    if (0 != bit_length % 8) {
        in_tmpt |= ((in_buf[i] << (i * 8)) & ((0xFF >> (8 - (bit_length % 8))) << (i * 8)));
    }

    for (i = 0; i < bit_length; i++) {
        if (in_tmpt & (1 << i)) {
            out_tmpt |= (1 << (bit_length - 1 - i));
        }
    }

    for (i = 0; i < bit_length / 8; i++) {
        out_buf[i] = ((out_tmpt >> (i * 8)) & 0xFF);
    }
    if (0 != bit_length % 8) {
        out_buf[i] &= (~(0xFF >> (8 - (bit_length % 8))));
        out_buf[i] |= ((out_tmpt >> (i * 8)) & (0xFF >> (8 - (bit_length % 8))));
    }
}

/**
 * @brief CRC custom config
 * @param[in] config: Pointer to CRC configuration
 * @retval
 * @note If you want to use a custom CRC check method, please call this function to configure the CRC check config.
 *       Then call crc_calc() to calculate the CRC check value, its parameter crc_method must be CRC_CUSTOM.
 */
void crc_custom_config(const crc_config_t* config) {
    memmove(&s_configs[CRC_CUSTOM], config, sizeof(crc_config_t));
    s_configs[CRC_CUSTOM].crc_method = CRC_CUSTOM;
}

/**
 * @brief CRC calculate
 * @param[in] crc_method: CRC check method
 * @param[in]  data_ptr: Pointer to the data to be checked
 * @param[in]  byte_length: byte length of data to be checked
 * @retval Check result
 * @note The smallest unit of data input is a byte
 */
uint32_t crc_calc(crc_method_t crc_method, const uint8_t* data_ptr, uint32_t byte_length) {
    uint8_t tmpdata = 0;
    uint8_t crc_width = s_configs[crc_method].crc_width;                  // CRC check Width Bits
    uint8_t crc_is_input_inv = s_configs[crc_method].crc_is_input_inv;    // CRC check input reverse flag
    uint8_t crc_is_output_inv = s_configs[crc_method].crc_is_output_inv;  // CRC check output reverse flag
    uint32_t crc_poly = s_configs[crc_method].crc_poly;                   // CRC check Polynomial
    uint32_t crc_init_value = s_configs[crc_method].crc_init_value;       // CRC check initial value
    uint32_t crc_xorout = s_configs[crc_method].crc_xorout;               // CRC check result XOR value
    uint32_t crc_value = 0;

    if (NULL == data_ptr || 0 == byte_length || CRC_METHOD_COUNT <= crc_method) {
        return crc_value;
    }

    /* Load initial value(INIT) */
    crc_value = crc_init_value;

    while (byte_length--) {
        if (true == crc_is_input_inv) {
            /* Reverse the input data(REFIN) */
            _inv_data_bit(data_ptr, 8, &tmpdata);
        } else {
            tmpdata = *data_ptr;
        }

        if (crc_width >= 8) {
            /* Need to align the highest bit of the byte data with the highest bit of the CRC checksum
               and then XOR them */
            crc_value ^= (tmpdata << (crc_width - 8));
        } else {
            /* When the CRC check width is less than 8 bits,
               align the highest bit of the CRC value with the highest bit of the byte data (bit 7) */
            crc_value <<= (8 - crc_width);
            crc_value ^= tmpdata;
        }
        for (uint8_t i = 0; i < 8; i++) {
            if (crc_width >= 8) {
                if (crc_value & (0x00000001 << (crc_width - 1))) {
                    crc_value <<= 1;
                    crc_value ^= crc_poly;
                } else {
                    crc_value <<= 1;
                }
            } else {
                /* The above is aligned to the 7th bit for easier data calculation,
                   so when XOR-ing with the CRC polynomial, it also needs to be shifted.*/
                if (crc_value & (0x00000001 << 7)) {
                    crc_value <<= 1;
                    crc_value ^= (crc_poly << (8 - crc_width));
                } else {
                    crc_value <<= 1;
                }
            }
        }
        if (crc_width >= 8) {
            ;
        } else {
            /* When the CRC check width is less than 8 bits, it’s aligned for easier data calculation,
            so it needs to be restored to its original position when outputting.*/
            crc_value >>= (8 - crc_width);
        }
        crc_value &= (0xFFFFFFFF >> (8 * sizeof(uint32_t) - crc_width)); /*截取CRC数据*/

        data_ptr++;
    }

    /* Reverse output data(REFOUT) */
    if (true == crc_is_output_inv) {
        _inv_data_bit((uint8_t*)&crc_value, crc_width, (uint8_t*)&crc_value);
    }

    /* Output result XOROUT value */
    crc_value ^= crc_xorout;

    return crc_value;
}

/****************EOF****************/
