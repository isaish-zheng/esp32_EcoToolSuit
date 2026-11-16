/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        srecord.h
* @author      zyd
* @version     v1.0.0
* @date        2026-07-27
* @brief       Parse .mot/.s19/.srec SRecord file:
                 - Get the descriptive information from S0 and save it in the property desc.
                 - Get data records from S3 and save them in the property ew_sections.
                 - Get the erase memory area info of the S3 record and save it in the property ew_sections.
                 - For other information, see the struct type srecord_t.
******************************************************************************
* @note
* SRecord format
*
*   - SRecord file is defined by Motorola company, which is an ASCII text file.
*   - File extension includes: .s19, .s28, .s37, .s, .s1, .s2, .s3, .sx, .srec, .exo, .mot, .mxt,
*     they are all the same format, their content has no difference, mainly used to 
      record the program records of microcontrollers, EPROM, and other types of programmable devices.
*   - SRecord file treats one line of text as a single record, each record consists of the following fields:
* 
*     Record_star    Type    Byte_count    Address    Data    CheckSum
*
* Field Function
*
*   - Record_start
*       A character 'S' to indicate the start of a record.
*   - Type
*       A character '0' to '9' to indicate the type of this record.
*   - Byte_count
*       A byte length, two hexadecimal characters, representing the total byte length of
*       the subsequent fields (address+data+checksum), minimum value is 0x3, maximum value is 0xFF.
*   - Address
*       2/3/4 byte length, 4/6/8 hexadecimal characters, representing the starting address of
*       this record (big endian byte order);
*   - Data
*       This record's data, two hexadecimal characters representing a byte;
*   - CheckSum
*       A byte length, two hexadecimal characters, representing the checksum of
*       the Byte_count & Address & Data fields, calculation formula is: 0xFF & (sum & 0xFF);
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __SRECORD_H
#define __SRECORD_H

#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "esp_heap_caps.h"
#include "esp_check.h"

#include "crc.h"
#include "utils.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Record start, a character 'S' */
#define SRECORD_START 'S'

/* SRecord record type */

/* Record header, 16-bit address, mainly describes supplier-related information,
   like files, products, suppliers, and so on. */
#define SRECORD_TYPE_HEAD '0'
/* Data record, 16-bit address, records data starting from this address.
   The data field can be empty. Used for 8-bit processors, like the 8051. */
#define SRECORD_TYPE_DATA_ADDR16 '1'
/* Data record, 24-bit address, records data starting from this address.
   The data field can be empty. */
#define SRECORD_TYPE_DATA_ADDR24 '2'
/* Data record, 32-bit address, records data starting from this address.
   The data field can be empty. */
#define SRECORD_TYPE_DATA_ADDR32 '3'
/* Undefined */
#define SRECORD_TYPE_UNDEFINED '4'
/* Counter, 16-bit, (optional) used to record the number of S1/S2/S3 records
   in a text file, maximum 65535, if exceeded S6 needs to be used. */
#define SRECORD_TYPE_COUNT_BIT16 '5'
/* Counter, 24-bit, (optional) used to record the number of S1/S2/S3 records
   in a text file, maximum 16777215. */
#define SRECORD_TYPE_COUNT_BIT24 '6'
/* Starting address (program termination), 32-bit address, indicating the starting address of
   the program execution (similar to the main function address). If the SREC file is only used for
   programming memory devices, this address information can be ignored.
   It also represents the end of the S3 record. */
#define SRECORD_TYPE_PGM_START_ADDR32 '7'
/* Starting address (program termination), 24-bit address, indicating the starting address of
   the program execution (similar to the main function address). If the SREC file is only used for
   programming memory devices, this address information can be ignored.
   It also represents the end of the S2 record. */
#define SRECORD_TYPE_PGM_START_ADDR24 '8'
/* Starting address (program termination), 16-bit address, indicating the starting address of
   the program execution (similar to the main function address). If the SREC file is only used for
   programming memory devices, this address information can be ignored.
   It also represents the end of the S1 record. */
#define SRECORD_TYPE_PGM_START_ADDR16 '9'


/* Max value of the field Byte_count in a record, maximum value is 255 bytes,
   inculde Address, Data, Checksum */
#define SRECORD_MAX_BYTE_COUNT (255)
/* Max length of a line, in chars, include Record_start, Type,  Address, Data, Checksum,
   and line break(max 2 chars), NULL termination, ((1 + 1 + SRECORD_MAX_BYTE_COUNT) * 2 + 2 + 1) */
#define SRECORD_MAX_LINE_LEN (517)

/* Srecord Erase and write(EW) section head structure type */
typedef struct __SRECORD_EW_SECTION_HEAD_T {
    /* Data address, bytes format, big endian */
    uint8_t data_addr_bytes[4];
    /* Data length, bytes format, big endian */
    uint8_t data_len_bytes[4];
    /* Begin line number in the original file(1 based) */
    uint32_t line_number_begin;
    /* End line number in the original file(1 based) */
    uint32_t line_number_end;
    /* Data address, 32-bit */
    uint32_t data_addr;
    /* Data length, in bytes */
    uint32_t data_len;
} srecord_ew_section_head_t;

/* Srecord Erase and write(EW) section structure type */
typedef struct __SRECORD_EW_SECTION_T {
    /* Head */
    srecord_ew_section_head_t head;
    /* Data */
    uint8_t *data;
} srecord_ew_section_t;

/* Srecord object structure type */
typedef struct __SRECORD_T {
    /* Program start address, bytes format, big endian */
    uint8_t pgm_addr_bytes[4];
    /* CRC, bytes format, big endian */
    uint8_t crc_bytes[4];
    /* File path */
    char *filepath;
    /* Description of the S0 record */
    char *desc;
    /* Count of EW memory sections */
    uint32_t ew_sections_count;
    /* Capacity of EW memory sections */
    uint32_t ew_sections_capacity;
    /* Erase and write(EW) memory section of the S3 record */
    srecord_ew_section_t *ew_sections;
    /* The amount of all EW memory sections data */
    uint32_t ew_data_amount;
} srecord_t;

/* Create the srecord structure object */
srecord_t* srecord_create(uint32_t init_ew_sections_capacity);

/* Parse a srecord file to a srecord structure object */
esp_err_t srecord_parse(const char* filepath, srecord_t* srecord);

/* Delete the srecord structure object */
void srecord_delete(srecord_t* srecord);

/* Print the srecord structure object's information */
esp_err_t srecord_print(srecord_t* srecord);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
