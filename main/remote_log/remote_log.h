/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        remote_log.h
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

#ifndef __REMOTE_LOG_H
#define __REMOTE_LOG_H

#include <stdarg.h>
#include "stdio.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Max length of remote log message buffer, include NULL termination */
#define REMOTE_LOG_MSG_MAX (256)

/* Remote log type */
typedef enum __REMOTE_LOG_TYPE_T {
    /* Normal text message */
    REMOTE_LOG_TYPE_MSG = 0,
    /* Progress message */
    REMOTE_LOG_TYPE_PRG,
    /* Finish message */
    REMOTE_LOG_TYPE_FIN,
    /* Warning message */
    REMOTE_LOG_TYPE_WRN,
    /* Error message */
    REMOTE_LOG_TYPE_ERR,
    /* JSON message */
    REMOTE_LOG_TYPE_JSON
} remote_log_type_t;

/**
 * @brief Remote log function type
 * @param[in] msg: Message, including NULL termination
 * @retval 0: success, -1: error
 * @note
 */
typedef int (*remote_log_fn_t)(const char* msg);

/* Register remote log function */
void remote_log_register_fn(remote_log_fn_t fn);

/* Remote log message */
int remote_log(remote_log_type_t t, const char *fmt, ...);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
