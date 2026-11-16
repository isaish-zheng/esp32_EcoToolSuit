/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        http_cors.h
* @author      zyd
* @version     v1.0.0
* @date        2026-07-27
* @brief       CORS (Cross-Origin Resource Sharing) handling module
******************************************************************************
* @note
* This module provides HTTP cross-origin request support, allowing frontend pages
* from different domains to access the ESP32's HTTP services.
* It is primarily used to handle cross-origin communication between web pages and ESP32.
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __HTTP_CORS_H
#define __HTTP_CORS_H

#include "esp_http_server.h"
#include "esp_check.h"

#ifdef __cplusplus
extern "C" {
#endif

/** 
 * Specifies which origins can access the server resources.
 * - "*" : Allow all origins
 * - "http://example.com" : Only allow specific origin
 */
#define CORS_ALLOW_ORIGIN "*"
/* Specifies the HTTP methods that clients can use. */
#define CORS_ALLOW_METHODS "GET, POST, PUT, DELETE, OPTIONS"
/**
 * Specifies custom HTTP headers that clients can include in requests.
 * - Content-Type : Request body format (e.g., application/json)
 * - Authorization : Authentication token
 * - X-Requested-With : Identifies AJAX requests (commonly used for CSRF protection)
 */
#define CORS_ALLOW_HEADERS "Content-Type, Authorization, X-Requested-With"

void cors_add_headers(httpd_req_t *req);

esp_err_t cors_options_handler(httpd_req_t *req);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
