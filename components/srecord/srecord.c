/**
****************************************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        srecord.c
* @author
* @version
* @date
* @brief       srecord 文件处理
* @license
****************************************************************************************************
* @attention
*
****************************************************************************************************
*/

/////////////////////////////////////////////////////////////////////////////////////////////////////
// 文件包含
/////////////////////////////////////////////////////////////////////////////////////////////////////

#include "srecord.h"

/** 打印日志的名称 */
static const char* TAG = "srecord";

/**
 * @brief Get the data field length(in bytes) of a line in S-record format, excluding the newline character
 * @param[in] line: A string representing a line in S-record format,
 *                  exclude the newline character, but must include NULL termination
 * @param[in] line_len: The length(in chars) of the input 'line'
 * @param[out] found_data_field_len: A pointer to a uint32_t variable to store the found data field length
 * @retval Calculated data field length(in bytes), -1: error
 * @note Supports S0, S3, and S7 record types */
static int _get_data_field_len(const char* line, uint32_t line_len, uint32_t* found_data_field_len) {
    ESP_RETURN_ON_FALSE(line && found_data_field_len, -1, TAG, "Invalid parameters");

    int record_byte_count = utils_hex_to_uint8(line + 2);
    ESP_RETURN_ON_FALSE(record_byte_count > 0, -1, TAG, "Get record byte count failed");

    uint32_t record_data_field_len = 0;
    uint32_t calc_data_field_len = 0;
    char record_type = line[1];

    switch (record_type) {
        case SRECORD_TYPE_DATA_ADDR32:
            record_data_field_len = record_byte_count - 4 - 1;
            calc_data_field_len = (line_len - 12 - 2) / 2;
            break;
        case SRECORD_TYPE_HEAD:
            record_data_field_len = record_byte_count - 2 - 1;
            calc_data_field_len = (line_len - 8 - 2) / 2;
            break;
        case SRECORD_TYPE_PGM_START_ADDR32:
            record_data_field_len = record_byte_count - 4 - 1;
            calc_data_field_len = (line_len - 12 - 2) / 2;
            break;
        default:
            ESP_RETURN_ON_FALSE(false, -1, TAG, "Unsupported record type: S%c", record_type);
    }

    *found_data_field_len = record_data_field_len;
    return calc_data_field_len;
}

/**
 * @brief Checksum of a line in S-record format, excluding the break line symbol
 * @param[in] line: A string representing a line in S-record format,
 *                  exclude the newline character, but must include NULL termination
 * @param[in] line_len: The length(in chars) of the input 'line'
 * @param[out] checksum: A string to store the calculated checksum,
 *                       must have enough space for 3 characters (2 upper-case hex digits + NULL termination)
 * @param[in] checksum_size: The size of the checksum buffer, must be at least 3
 * @retval 0: success, -1: error
 * @note
 */
static int _checksum_of_line(const char* line, uint32_t line_len, char* checksum, size_t checksum_size) {
    ESP_RETURN_ON_FALSE(line && checksum && checksum_size >= 3, -1, TAG, "Invalid parameters");

    uint32_t sum = 0;
    int val = 0;

    for (int i = 2; i < line_len - 2; i += 2) {
        val = utils_hex_to_uint8(line + i);
        if (val == -1) {
            return -1;
        }
        sum += val;
    }

    utils_uint8_to_hex_str((uint8_t)(0xFF - (sum & 0xFF)), checksum);

    return 0;
}

/**
 * @brief Append a new EW section to the srecord structure object
 * @param[inout] srecord: A pointer to a srecord structure object
 * @param[in] section_head: A pointer to the section head structure
 * @retval 0: success, -1: error
 * @note Even if the operation fails, no memory will be released,
 *       and it must be handled manually afterward.
 *       If failed, the count of EW sections won't go up.
 */
static int _append_ew_section(srecord_t* srecord, const srecord_ew_section_head_t* section_head) {
    ESP_RETURN_ON_FALSE(srecord && section_head, -1, TAG, "Invalid parameters");

    srecord->ew_sections_count++;

    if (srecord->ew_sections_count > srecord->ew_sections_capacity) {
        srecord_ew_section_t* new_ew_sections =
            heap_caps_realloc(srecord->ew_sections, srecord->ew_sections_count * sizeof(srecord_ew_section_t),
                              MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!new_ew_sections) {
            srecord->ew_sections_count--;
            ESP_RETURN_ON_FALSE(false, -1, TAG, "Failed to re-allocate memory for srecord EW sections array");
        }
        srecord->ew_sections = new_ew_sections;
        srecord->ew_sections_capacity = srecord->ew_sections_count;
    }

    srecord->ew_sections[srecord->ew_sections_count - 1].data = NULL;
    memcpy(&srecord->ew_sections[srecord->ew_sections_count - 1].head, section_head, sizeof(srecord_ew_section_head_t));

    return 0;
}

/**
 * @brief Create the srecord structure object
 * @param[in] init_ew_sections_capacity: The initial capacity of the erase and write(EW) sections array, 0: no pre-allocation
 * @retval A pointer to a srecord structure object to store the parsed srecord data
 * @note You must call srecord_free() to free the srecord object memory allocated by this function
 */
srecord_t* srecord_create(uint32_t init_ew_sections_capacity) {
    srecord_t* srecord = heap_caps_calloc(1, sizeof(srecord_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_RETURN_ON_FALSE(srecord, NULL, TAG, "Failed to allocate memory for srecord structure object");

    if (init_ew_sections_capacity == 0) {
        return srecord;
    }

    srecord->ew_sections =
        heap_caps_calloc(init_ew_sections_capacity, sizeof(srecord_ew_section_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!srecord->ew_sections) {
        free(srecord);
        ESP_RETURN_ON_FALSE(srecord, NULL, TAG, "Failed to allocate memory for srecord EW sections array");
    }

    for (int i = 0; i < init_ew_sections_capacity; i++) {
        srecord->ew_sections[i].data = NULL;
    }

    srecord->ew_sections_capacity = init_ew_sections_capacity;

    return srecord;
}

/**
 * @brief Parse a srecord file to a srecord structure object
 * @param[in] filepath: The path of the srecord file to be parsed
 * @param[out] srecord: A pointer to a srecord structure object to store the parsed srecord data
 * @retval A value of esp_err_t type
 * @note
 */
esp_err_t srecord_parse(const char* filepath, srecord_t* srecord) {
    esp_err_t ret = ESP_OK;
    ESP_RETURN_ON_FALSE(filepath && srecord, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");
    
    /* File pointer to the srecord file */
    FILE* fp = NULL;
    /* Line string to store a full record read from the srecord file */
    char* line_str = NULL;

    /* Allocate buffer memory */
    line_str = heap_caps_calloc(SRECORD_MAX_LINE_LEN, sizeof(char), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_GOTO_ON_FALSE(line_str, ESP_ERR_NO_MEM, err, TAG, "Failed to allocate buffer memory for line_str");

    srecord->filepath = strdup(filepath);
    ESP_GOTO_ON_FALSE(srecord->filepath, ESP_ERR_NO_MEM, err, TAG, "Failed to allocate buffer memory for filepath");

    /* Variables used to split the line string into record_type, record_byte_count_str,
       record_address_str, record_data_field_str, record_checksum_str.
       A line string like "S31500F980080100000001000004123456789ABC0000F9\r\n\0" */

    /* Record type string, e.g. '3' */
    char record_type = '\0';
    /* Record byte count string, e.g. "15\0" */
    // char record_byte_count_str[3] = {0};
    /* Record address string, e.g. "00F98008\0" */
    // char record_address_str[9] = {0};
    /* Record data field string, e.g. "0100000001000004123456789ABC0000\0" */
    // char record_data_field_str[SRECORD_MAX_LINE_LEN] = {0};
    /*  Record checksum string, e.g. "F9\0" */
    char record_checksum_str[3] = {0};

    /* The length(in chars) of the line string read from the srecord file*/
    size_t line_len = 0;

    /* The length(in bytes) found in the current record, including the address and checksum */
    // uint32_t record_byte_count = 0;
    /* The length(in bytes) of the data by 'record_byte_count' in the current record */
    uint32_t record_data_field_len = 0;
    /* The calculated length(in bytes) of the data field in the current  record */
    uint32_t calc_data_field_len = 0;
    /* The length of the data(in bytes) in the previous S3 record, used to check if the current S3 record
       is continuous with the previous one */
    uint32_t record_data_field_len_previous = 0;

    /* The address of the current S3 record */
    uint32_t record_address = 0;
    /* The address of the previous S3 record, used to check if the current S3 record
       is continuous with the previous one */
    uint32_t record_address_previous = 0;

    /* The line number of the current record in the source file, 1 based */
    uint32_t line_number_of_file = 0;
    /* The line number of the first S3 record, 1 based */
    uint32_t line_number_of_first_s3_record = 0;
    /* The count of S3 records found, 1 based */
    uint32_t s3_record_count = 0;

    /* The line number of the current section's begining in the source file, 1 based */
    uint32_t line_number_section_begin = 0;
    /* The line number of the current section's ending in the source file, 1 based */
    uint32_t line_number_section_end = 0;
    /* The length of a section data, in bytes */
    uint32_t section_data_len = 0;
    /* The start address of a section data */
    uint32_t section_data_addr = 0;

    /* Open the srecord file */
    fp = fopen(srecord->filepath, "r");
    ESP_GOTO_ON_FALSE(fp, ESP_FAIL, err, TAG, "Failed to open file: %s", filepath);

    /* Read each line in the srecord file, and parse S0, S3, S7 record type;
       Get the descorption string from S0 record, the start address of program from S7 record,
       the count of EW sections and their head info from S3 record */

    while (fgets(line_str, SRECORD_MAX_LINE_LEN, fp)) {
        line_number_of_file++;

        line_str = utils_str_trim(line_str);
        line_len = strlen(line_str);

        /* Check format */
        ESP_GOTO_ON_FALSE(line_str[0] == SRECORD_START, ESP_FAIL, err, TAG, "Not S-record format at line %d",
                          line_number_of_file);

        /* Check line string length is even */
        ESP_GOTO_ON_FALSE(line_len % 2 == 0, ESP_FAIL, err, TAG, "Line length is not even at line %d",
                          line_number_of_file);

        /* Check data field length */
        calc_data_field_len = _get_data_field_len(line_str, line_len, &record_data_field_len);
        ESP_GOTO_ON_FALSE(calc_data_field_len == record_data_field_len, ESP_FAIL, err, TAG,
                          "Data length mismatched at line %d, calculated: %d, found: %d", line_number_of_file,
                          calc_data_field_len, record_data_field_len);

        /* Checksum */
        ESP_GOTO_ON_FALSE(0 == _checksum_of_line(line_str, line_len, record_checksum_str, sizeof(record_checksum_str)),
                          ESP_FAIL, err, TAG, "Checksum failed at line %d", line_number_of_file);
        ESP_GOTO_ON_FALSE(0 == strcmp(record_checksum_str, line_str + line_len - 2), ESP_FAIL, err, TAG,
                          "Checksum failed at line %d, calculated: %s, found: %s", line_number_of_file,
                          record_checksum_str, line_str + line_len - 2);

        /* Get record type */
        record_type = line_str[1];

        /* Match record type, and parse it */
        switch (record_type) {
            /* S3 */
            case SRECORD_TYPE_DATA_ADDR32:
                /* Get data address */
                ESP_GOTO_ON_FALSE(0 == utils_hex_to_uint32(&line_str[4], &record_address), ESP_FAIL, err, TAG,
                                  "Get data address failed at line %d", line_number_of_file);

                /* If this is the first S3 record, save the information, then continue */
                if (s3_record_count == 0) {
                    record_data_field_len_previous = record_data_field_len;
                    record_address_previous = record_address;
                    s3_record_count++;

                    line_number_of_first_s3_record = line_number_of_file;

                    line_number_section_begin = line_number_of_file;
                    line_number_section_end = line_number_of_file;
                    section_data_len += record_data_field_len;
                    section_data_addr = record_address;
                    continue;
                }

                /* If this is not the first S3 record, check if the line is continuous */
                ESP_GOTO_ON_FALSE(line_number_of_file - s3_record_count == line_number_of_first_s3_record, ESP_FAIL,
                                  err, TAG, "Line is not continuous at line %d", line_number_of_file);

                /* If this is not the first S3 record, check if the address is increasing */
                ESP_GOTO_ON_FALSE(record_address > record_address_previous, ESP_FAIL, err, TAG,
                                  "Address is not increasing at line %d", line_number_of_file);

                /* If the address is not continuous, save current section, then start a new section */
                if (record_address - record_address_previous != record_data_field_len_previous) {
                    line_number_section_end = line_number_of_file - 1;

                    /* Save current section */
                    srecord_ew_section_head_t head = {
                        .data_addr_bytes = {0},
                        .data_len_bytes = {0},
                        .line_number_begin = line_number_section_begin,
                        .line_number_end = line_number_section_end,
                        .data_addr = section_data_addr,
                        .data_len = section_data_len,
                    };
                    utils_uint32_to_bytes_be(section_data_addr, head.data_addr_bytes);
                    utils_uint32_to_bytes_be(section_data_len, head.data_len_bytes);
                    ESP_GOTO_ON_FALSE(0 == _append_ew_section(srecord, &head), ESP_FAIL, err, TAG,
                                      "Failed to append the %dth EW section", srecord->ew_sections_count + 1);

                    /* Start a new section */
                    line_number_section_begin = line_number_of_file;
                    line_number_section_end = line_number_of_file;
                    section_data_len = 0;
                    section_data_addr = record_address;
                }

                record_data_field_len_previous = record_data_field_len;
                record_address_previous = record_address;
                s3_record_count++;

                section_data_len += record_data_field_len;
                break;

                /* S0 */
            case SRECORD_TYPE_HEAD:

                /* Get description */
                srecord->desc =
                    heap_caps_calloc(record_data_field_len + 1, sizeof(char), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
                ESP_GOTO_ON_FALSE(srecord->desc, ESP_ERR_NO_MEM, err, TAG,
                                  "Failed to allocate buffer memory for srecord->desc");
                line_str[8 + record_data_field_len * 2] = '\0';
                ESP_GOTO_ON_FALSE(record_data_field_len ==
                                      utils_hex_str_to_ascii(&line_str[8], srecord->desc, record_data_field_len + 1),
                                  ESP_FAIL, err, TAG, "Get description failed at line %d", line_number_of_file);
                break;

                /* S7 */
            case SRECORD_TYPE_PGM_START_ADDR32:
                /* Get program start address */
                ESP_GOTO_ON_FALSE(
                    sizeof(srecord->pgm_addr_bytes) ==
                        utils_hex_str_to_bytes(&line_str[4], srecord->pgm_addr_bytes, sizeof(srecord->pgm_addr_bytes)),
                    ESP_FAIL, err, TAG, "Get program start address bytes failed at line %d", line_number_of_file);
                break;

            default:
                ESP_GOTO_ON_FALSE(false, ESP_FAIL, err, TAG, "Unsupported record type at line %d: S%c",
                                  line_number_of_file, record_type);
                break;
        }
    }

    /* Save last section */
    srecord_ew_section_head_t head = {
        .data_addr_bytes = {0},
        .data_len_bytes = {0},
        .line_number_begin = line_number_section_begin,
        .line_number_end = line_number_section_end,
        .data_addr = section_data_addr,
        .data_len = section_data_len,
    };
    utils_uint32_to_bytes_be(section_data_addr, head.data_addr_bytes);
    utils_uint32_to_bytes_be(section_data_len, head.data_len_bytes);
    ESP_GOTO_ON_FALSE(0 == _append_ew_section(srecord, &head), ESP_ERR_NO_MEM, err, TAG,
                      "Failed to append the %dth EW section", srecord->ew_sections_count + 1);

    /* According to previous parse result, read each line in the srecord file again, and parse S3 record type;
       Get the data of every EW section */

    line_number_of_file = 0;
    rewind(fp);
    /* Point to the EW section data */
    uint8_t* p = NULL;
    /* Section index */
    uint32_t i = 0;

    while (fgets(line_str, SRECORD_MAX_LINE_LEN, fp) && i < srecord->ew_sections_count) {
        line_number_of_file++;

        line_str = utils_str_trim(line_str);

        /* If this line is the beginning of an EW section, allocate buffer memory for section data */
        if (line_number_of_file == srecord->ew_sections[i].head.line_number_begin) {
            srecord->ew_sections[i].data = heap_caps_calloc(srecord->ew_sections[i].head.data_len, sizeof(uint8_t),
                                                            MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
            ESP_GOTO_ON_FALSE(srecord->ew_sections[i].data, ESP_ERR_NO_MEM, err, TAG,
                              "Failed to allocate buffer memory for section %d data", i + 1);
            p = srecord->ew_sections[i].data;
        }

        /* If this line belongs to the current section, get data field data */
        if (line_number_of_file >= srecord->ew_sections[i].head.line_number_begin &&
            line_number_of_file <= srecord->ew_sections[i].head.line_number_end) {
            record_data_field_len = (strlen(&line_str[12]) - 2) / 2;
            ESP_GOTO_ON_FALSE(record_data_field_len == utils_hex_str_to_bytes(&line_str[12], p, record_data_field_len),
                              ESP_FAIL, err, TAG, "Get data field data at line %d for section %d", line_number_of_file,
                              i + 1);
            p += record_data_field_len;
        }

        /* If this line is the end of an EW section, move to the next section */
        if (line_number_of_file == srecord->ew_sections[i].head.line_number_end) {
            i++;
        }
    }

    /* CRC check for all EW section data */

    /* CRC check result */
    // uint32_t crc_result = 0xFFFFFFFF;
    /* CRC check output XOR value */
    // uint32_t crc_xorout = 0xFFFFFFFF;
    /* CRC configuration*/
    // crc_config_t crc_config = {.crc_method = CRC_CUSTOM,
    //                            .crc_width = 32,
    //                            .crc_is_input_inv = false,
    //                            .crc_is_output_inv = false,
    //                            .crc_poly = 0x04C11DB7,
    //                            .crc_init_value = 0xFFFFFFFF,
    //                            .crc_xorout = 0x00000000};

    // for (i = 0; i < srecord->ew_sections_count; i++) {
    //     crc_config.crc_init_value = crc_result;
    //     crc_custom_config(&crc_config);
    //     crc_result = crc_calc(CRC_CUSTOM, srecord->ew_sections[i].data, srecord->ew_sections[i].head.data_len);
    //     srecord->ew_data_total += srecord->ew_sections[i].head.data_len;
    // }
    // srecord->crc = crc_result ^ crc_xorout;

    uint32_t crc = ~0xFFFFFFFF;
    for (i = 0; i < srecord->ew_sections_count; i++) {
        crc = esp_rom_crc32_be(crc, srecord->ew_sections[i].data, srecord->ew_sections[i].head.data_len);
        srecord->ew_data_amount += srecord->ew_sections[i].head.data_len;
    }
    utils_uint32_to_bytes_be(~crc ^ 0xFFFFFFFF, srecord->crc_bytes);
    
err:
    if (fp) {
        fclose(fp);
    }

    if (line_str) {
        free(line_str);
    }

    return ret;
}

/**
 * @brief Delete the srecord structure object
 * @param[out] srecord: A pointer to a srecord structure object to store the parsed srecord data
 * @retval
 * @note You must call this function to free the srecord object memory allocated by srecord_create()
 */
void srecord_delete(srecord_t* srecord) {
    if (!srecord) {
        return;
    }

    if (srecord->ew_sections) {
        for (uint32_t i = 0; i < srecord->ew_sections_capacity; i++) {
            if (srecord->ew_sections[i].data) {
                free(srecord->ew_sections[i].data);
            }
        }
        free(srecord->ew_sections);
    }

    if (srecord->filepath) {
        free(srecord->filepath);
    }

    if (srecord->desc) {
        free(srecord->desc);
    }
    
    free(srecord);
}

/**
 * @brief Print the srecord structure object's information
 * @param[out] srecord: A pointer to a srecord structure object to store the parsed srecord data
 * @retval
 * @note A value of esp_err_t type
 */
esp_err_t srecord_print(srecord_t* srecord) {
    ESP_RETURN_ON_FALSE(srecord, ESP_ERR_INVALID_ARG, TAG, "Invalid parameters");

    ESP_RETURN_ON_FALSE(srecord->filepath, ESP_FAIL, TAG, "No file path");
    ESP_LOGI(TAG, "File path: %s", srecord->filepath);

    ESP_RETURN_ON_FALSE(srecord->desc, ESP_FAIL, TAG, "No description");
    ESP_LOGI(TAG, "Description: %s", srecord->desc);

    ESP_RETURN_ON_FALSE(srecord->ew_sections_count > 0 && srecord->ew_sections, ESP_FAIL, TAG, "No EW sections");
    for (uint32_t i = 0; i < srecord->ew_sections_count; i++) {
        ESP_LOGI(TAG,
                 "Section %d: begin_line=%d, end_line=%d, addr=0x%02X%02X%02X%02X, "
                 "len=0x%02X%02X%02X%02X(%d)",
                 i + 1, srecord->ew_sections[i].head.line_number_begin, srecord->ew_sections[i].head.line_number_end,
                 srecord->ew_sections[i].head.data_addr_bytes[0], srecord->ew_sections[i].head.data_addr_bytes[1],
                 srecord->ew_sections[i].head.data_addr_bytes[2], srecord->ew_sections[i].head.data_addr_bytes[3],
                 srecord->ew_sections[i].head.data_len_bytes[0], srecord->ew_sections[i].head.data_len_bytes[1],
                 srecord->ew_sections[i].head.data_len_bytes[2], srecord->ew_sections[i].head.data_len_bytes[3],
                 srecord->ew_sections[i].head.data_len);
    }

    ESP_LOGI(TAG, "CRC for all section total %d bytes: 0x%02X%02X%02X%02X", srecord->ew_data_amount,
             srecord->crc_bytes[0], srecord->crc_bytes[1], srecord->crc_bytes[2], srecord->crc_bytes[3]);

    ESP_LOGI(TAG, "Program start address: 0x%02X%02X%02X%02X", srecord->pgm_addr_bytes[0], srecord->pgm_addr_bytes[1],
             srecord->pgm_addr_bytes[2], srecord->pgm_addr_bytes[3]);

    return ESP_OK;
}

/****************EOF****************/
