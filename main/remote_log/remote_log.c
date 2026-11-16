/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        remote_log.c
* @author      zyd
* @version     v1.0.0
* @date        2026-08-15
* @brief       
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#include "remote_log.h"

/* Remote log function, should register it by remote_log_register_fn */
static remote_log_fn_t s_remote_log_fn = NULL;

/**
 * @brief Convert remote log type to string
 * @param[in] t: Remote log type
 * @retval Converted string
 * @note
 */
static const char* _log_type_to_str(remote_log_type_t t) {
    switch (t) {
        case REMOTE_LOG_TYPE_MSG:
            return "MSG";
        case REMOTE_LOG_TYPE_PRG:
            return "PRG";
        case REMOTE_LOG_TYPE_FIN:
            return "FIN";
        case REMOTE_LOG_TYPE_WRN:
            return "WRN";
        case REMOTE_LOG_TYPE_ERR:
            return "ERR";
        case REMOTE_LOG_TYPE_JSON:
            return "JSON";
        default:
            return "UNKNOWN";
    }
}

/**
 * @brief Remote log message
 * @param[in] t: Remote log type
 * @param[in] fmt: Format string
 * @param[in] ...: Arguments
 * @retval 0: success, -1: error
 * @note e.g. "[MSG]Hello world\0"
 */
int remote_log(remote_log_type_t t, const char *fmt, ...) {
    if (!s_remote_log_fn || !fmt) {
        return -1;
    }

    char buf[REMOTE_LOG_MSG_MAX] = {0};
    int pos = 0;
    int remaining = REMOTE_LOG_MSG_MAX;

    /* Add head */
    pos += snprintf(buf + pos, remaining - pos, "[%s]", _log_type_to_str(t));

    /* Add content */
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf + pos, remaining - pos, fmt, args);
    va_end(args);

    /* Add ellipsis tail if overflow */
    if (len >= remaining - pos) {
        snprintf(buf + REMOTE_LOG_MSG_MAX - 4, 4, "...");
    }

    /* Ensure ends with NUll termination */
    buf[REMOTE_LOG_MSG_MAX - 1] = '\0';

    return s_remote_log_fn(buf);
}

/**
 * @brief Register remote log function
 * @param[in] fn: Fuction of remote log, NULL means unregister
 * @retval
 * @note After register a valid function, it will be called in remote_log
 */
void remote_log_register_fn(remote_log_fn_t fn) {
    s_remote_log_fn = fn;
}

/****************EOF****************/
