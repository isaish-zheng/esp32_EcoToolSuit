/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        http_cors.c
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

#include "http_cors.h"

/**
 * @brief Add CORS headers to HTTP response
 * @param[in] req: HTTP request handle
 * @retval
 * @note
 */
void cors_add_headers(httpd_req_t *req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", CORS_ALLOW_ORIGIN);
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", CORS_ALLOW_METHODS);
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", CORS_ALLOW_HEADERS);
    httpd_resp_set_hdr(req, "Access-Control-Max-Age", "86400");
}

/**
 * @brief CORS preflight request handler
 * @param[in] req: HTTP request handle
 * @retval A value of type esp_err_t
 * @note
 * ```
 * Handles the OPTIONS preflight request sent by browsers.
 * The preflight request asks the server whether cross-origin access is allowed
 * before making the actual request.
 * 
 * A preflight request is sent when the request meets any of the following criteria:
 * - Uses non-simple methods such as PUT, DELETE, PATCH
 * - Uses non-simple Content-Type such as application/json
 * - Uses custom request headers such as Authorization
 * ```
 */
esp_err_t cors_options_handler(httpd_req_t *req) {
    cors_add_headers(req);
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

/****************EOF****************/
