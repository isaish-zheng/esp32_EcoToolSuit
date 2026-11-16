/**
******************************************************************************
* SPDX-License-Identifier: Apache-2.0
*
* @file        uds_type.h
* @author      zyd
* @version     v1.0.0
* @date        2026-07-27
* @brief       Data type definitions and macro definitions
*              used in the UDS protocol ISO 14229-1:2013
******************************************************************************
* @note
******************************************************************************
* @attention
******************************************************************************
*/

#ifndef __UDS_TYPE_H
#define __UDS_TYPE_H

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#include "can_wrap.h"
#include "esp_isotp.h"

#ifdef __cplusplus
extern "C" {
#endif

/* UDS Service ids defined in ISO 14229-1:2013 */

#define UDS_SI_DiagnosticSessionControl (0x10)
#define UDS_SI_ECUReset (0x11)
#define UDS_SI_SecurityAccess (0x27)
#define UDS_SI_CommunicationControl (0x28)
#define UDS_SI_TesterPresent (0x3E)
#define UDS_SI_AccessTimingParameter (0x83)
#define UDS_SI_SecuredDataTransmission (0x84)
#define UDS_SI_ControlDTCSetting (0x85)
#define UDS_SI_ResponseOnEvent (0x86)
#define UDS_SI_LinkControl (0x87)
#define UDS_SI_ReadDataByIdentifier (0x22)
#define UDS_SI_ReadMemoryByAddress (0x23)
#define UDS_SI_ReadScalingDataByIdentifier (0x24)
#define UDS_SI_ReadDataByPeriodicIdentifier (0x2A)
#define UDS_SI_DynamicallyDefineDataIdentifier (0x2C)
#define UDS_SI_WriteDataByIdentifier (0x2E)
#define UDS_SI_WriteMemoryByAddress (0x3D)
#define UDS_SI_ClearDiagnosticInformation (0x14)
#define UDS_SI_ReadDTCInformation (0x19)
#define UDS_SI_InputOutputControlByIdentifier (0x2F)
#define UDS_SI_RoutineControl (0x31)
#define UDS_SI_RequestDownload (0x34)
#define UDS_SI_RequestUpload (0x35)
#define UDS_SI_TransferData (0x36)
#define UDS_SI_RequestTransferExit (0x37)
#define UDS_SI_RequestFileTransfer (0x38)
#define UDS_SI_Authentication (0x29)
/* Negative response */
#define UDS_NR_SI (0x7F)
/* Server wants more time */
#define UDS_NRC_EXTENDED_TIMING (0x78)
/* Positive response offset */
#define UDS_SI_POSITIVE_RESPONSE (0x40)

/* Diagnostic Session Control Parameters */

/* Default Session */
#define UDS_SVC_PARAM_DSC_DS (0x01)
/* ECU Programming Session */
#define UDS_SVC_PARAM_DSC_ECUPS (0x02)
/* ECU Extended Diagnostic Session */
#define UDS_SVC_PARAM_DSC_ECUEDS (0x03)
/* Safety System Diagnostic Session */
#define UDS_SVC_PARAM_DSC_SSDS (0x04)

/* ECU Reset Parameters */

/* Hard Reset */
#define UDS_SVC_PARAM_ER_HR (0x01)
/* Key Off on Reset */
#define UDS_SVC_PARAM_ER_KOFFONR (0x02)
/* Soft Reset */
#define UDS_SVC_PARAM_ER_SR (0x03)
/* Enable Rapid Power Shutdown */
#define UDS_SVC_PARAM_ER_ERPSD (0x04)
/* Disable Rapid Power Shutdown */
#define UDS_SVC_PARAM_ER_DRPSD (0x05)

/* Security Access Parameters */

/* Request Seed */
#define UDS_SVC_PARAM_SA_RSD_1 (0x01)
/* Request Seed */
#define UDS_SVC_PARAM_SA_RSD_3 (0x03)
/* Request Seed */
#define UDS_SVC_PARAM_SA_RSD_5 (0x05)
/* Request Seed (odd numbers) */
#define UDS_SVC_PARAM_SA_RSD_MIN (0x07)
/* Request Seed (odd numbers) */
#define UDS_SVC_PARAM_SA_RSD_MAX (0x5F)
/* Send Key */
#define UDS_SVC_PARAM_SA_SK_2 (0x02)
/* Send Key */
#define UDS_SVC_PARAM_SA_SK_4 (0x04)
/* Send Key */
#define UDS_SVC_PARAM_SA_SK_6 (0x06)
/* Send Key (even numbers) */
#define UDS_SVC_PARAM_SA_SK_MIN (0x08)
/* Send Key (even numbers) */
#define UDS_SVC_PARAM_SA_SK_MAX (0x60)

/* Communication Control Parameters */

/* Enable Rx and Tx */
#define UDS_SVC_PARAM_CC_ERXTX (0x00)
/* Enable Rx and Disable Tx */
#define UDS_SVC_PARAM_CC_ERXDTX (0x01)
/* Disable Rx and Enable Tx */
#define UDS_SVC_PARAM_CC_DRXETX (0x02)
/* Disable Rx and Tx */
#define UDS_SVC_PARAM_CC_DRXTX (0x03)
/* Enable Rx And Disable Tx With Enhanced Address Information */
#define UDS_SVC_PARAM_CC_ERXDTXWEAI (0x04)
/* Enable Rx And Tx With Enhanced Address Information */
#define UDS_SVC_PARAM_CC_ERXTXWEAI (0x05)
/* Application (01b) */
#define UDS_SVC_PARAM_CC_FLAG_APPL (0x01)
/* NetworkManagement (10b) */
#define UDS_SVC_PARAM_CC_FLAG_NWM (0x02)
/* Disable/Enable specified communicationType (see Flags APPL/NMW) */
#define UDS_SVC_PARAM_CC_FLAG_DESCTIRNCN (0x00)
/* In the receiving node and all connected networks */
/* Disable/Enable network which request is received on */
#define UDS_SVC_PARAM_CC_FLAG_DENWRIRO (0xF0)
/* Disable/Enable specific network identified by network number (minimum value) */
#define UDS_SVC_PARAM_CC_FLAG_DESNIBNN_MIN (0x10)
/* Disable/Enable specific network identified by network number (maximum value) */
#define UDS_SVC_PARAM_CC_FLAG_DESNIBNN_MAX (0xE0)
/* Mask for DESNIBNN bits */
#define UDS_SVC_PARAM_CC_FLAG_DESNIBNN_MASK (0xF0)

/* Control DTC Setting Parameters */

/* The server(s) shall resume the setting of diagnostic trouble codes */
#define UDS_SVC_PARAM_CDTCS_ON (0x01)
/* The server(s) shall stop the setting of diagnostic trouble codes */
#define UDS_SVC_PARAM_CDTCS_OFF (0x02)

/* Read Data By Identifier Parameters */

/* bootSoftwareIdentificationDataIdentifier */
#define UDS_SVC_PARAM_DI_BSIDID (0xF180)
/* applicationSoftwareIdentificationDataIdentifier */
#define UDS_SVC_PARAM_DI_ASIDID (0xF181)
/* applicationDataIdentificationDataIdentifier */
#define UDS_SVC_PARAM_DI_ADIDID (0xF182)
/* bootSoftwareIdentificationDataIdentifier */
#define UDS_SVC_PARAM_DI_BSFPDID (0xF183)
/* applicationSoftwareFingerprintDataIdentifier */
#define UDS_SVC_PARAM_DI_ASFPDID (0xF184)
/* applicationDataFingerprintDataIdentifier */
#define UDS_SVC_PARAM_DI_ADFPDID (0xF185)
/* activeDiagnosticSessionDataIdentifier */
#define UDS_SVC_PARAM_DI_ADSDID (0xF186)
/* vehicleManufacturerSparePartNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_VMSPNDID (0xF187)
/* vehicleManufacturerECUSoftwareNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_VMECUSNDID (0xF188)
/* vehicleManufacturerECUSoftwareVersionNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_VMECUSVNDID (0xF189)
/* systemSupplierIdentifierDataIdentifier */
#define UDS_SVC_PARAM_DI_SSIDDID (0xF18A)
/* ECUManufacturingDateDataIdentifier */
#define UDS_SVC_PARAM_DI_ECUMDDID (0xF18B)
/* ECUSerialNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_ECUSNDID (0xF18C)
/* supportedFunctionalUnitsDataIdentifier */
#define UDS_SVC_PARAM_DI_SFUDID (0xF18D)
/* vehicleManufacturerKitAssemblyPartNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_VMKAPNDID (0xF18E)
/* VINDataIdentifier */
#define UDS_SVC_PARAM_DI_VINDID (0xF190)
/** vehicleManufacturerECUHardwareNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_VMECUHNDID (0xF191)
/* systemSupplierECUHardwareNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_SSECUHWNDID (0xF192)
/* systemSupplierECUHardwareVersionNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_SSECUHWVNDID (0xF193)
/* systemSupplierECUSoftwareNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_SSECUSWNDID (0xF194)
/* systemSupplierECUSoftwareVersionNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_SSECUSWVNDID (0xF195)
/* exhaustRegulationOrTypeApprovalNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_EROTANDID (0xF196)
/* systemNameOrEngineTypeDataIdentifier */
#define UDS_SVC_PARAM_DI_SNOETDID (0xF197)
/* repairShopCodeOrTesterSerialNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_RSCOTSNDID (0xF198)
/* programmingDateDataIdentifier */
#define UDS_SVC_PARAM_DI_PDDID (0xF199)
/* calibrationRepairShopCodeOrCalibrationEquipmentSerialNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_CRSCOCESNDID (0xF19A)
/* calibrationDateDataIdentifier */
#define UDS_SVC_PARAM_DI_CDDID (0xF19B)
/* calibrationEquipmentSoftwareNumberDataIdentifier */
#define UDS_SVC_PARAM_DI_CESWNDID (0xF19C)
/* ECUInstallationDateDataIdentifier */
#define UDS_SVC_PARAM_DI_EIDDID (0xF19D)
/* ODXFileDataIdentifier */
#define UDS_SVC_PARAM_DI_ODXFDID (0xF19E)
/* entityDataIdentifier */
#define UDS_SVC_PARAM_DI_EDID (0xF19F)

/* Routine Control Parameters */

/* Start Routine */
#define UDS_SVC_PARAM_RC_STR (0x01)
/* Stop Routine */
#define UDS_SVC_PARAM_RC_STPR (0x02)
/* Request Routine Results */
#define UDS_SVC_PARAM_RC_RRR (0x03)
/* routineIdentifier: ISO-14229-1:2013 §F.1 p.375 */
/* routineIdentifier: DeployLoopRoutineID */
#define UDS_SVC_PARAM_RC_RID_DLRI_ (0xE200)
/* routineIdentifier: eraseMemory */
#define UDS_SVC_PARAM_RC_RID_EM_ (0xFF00)
/* routineIdentifier: checkProgrammingDependencies */
#define UDS_SVC_PARAM_RC_RID_CPD_ (0xFF01)
/* routineIdentifier: eraseMirrorMemoryDTCs */
#define UDS_SVC_PARAM_RC_RID_EMMDTC_ (0xFF02)

/* UDS Negative Response Code Enum Type */
typedef enum __UDS_NRC_T {
    /* Positive Response */
    UDS_NRC_PR = 0x00,
    /* General Reject */
    UDS_NRC_GR = 0x10,
    /* Service Not Supported */
    UDS_NRC_SNS = 0x11,
    /* Sub Function Not Supported */
    UDS_NRC_SFNS = 0x12,
    /* Incorrect Message Length Or Invalid Format */
    UDS_NRC_IMLOIF = 0x13,
    /* Response Too Long */
    UDS_NRC_RTL = 0x14,
    /* Busy Repeat Request */
    UDS_NRC_BRR = 0x21,
    /* Conditions Not Correct */
    UDS_NRC_CNC = 0x22,
    /* Request Sequence Error */
    UDS_NRC_RSE = 0x24,
    /* No Response From Subnet Component */
    UDS_NRC_NRFSC = 0x25,
    /* Failure Prevents Execution Of Requested Action */
    UDS_NRC_FPEORA = 0x26,
    /* Request Out Of Range */
    UDS_NRC_ROOR = 0x31,
    /* Security Access Denied */
    UDS_NRC_SAD = 0x33,
    /* Authentication Required */
    UDS_NRC_AR = 0x34,
    /* Invalid Key */
    UDS_NRC_IK = 0x35,
    /* Exceeded Number Of Attempts */
    UDS_NRC_ENOA = 0x36,
    /* Required Time Delay Not Expired */
    UDS_NRC_RTDNE = 0x37,
    /* Secure Data Transmission Required */
    UDS_NRC_SDTR = 0x38,
    /* Secure Data Transmission Not Allowed */
    UDS_NRC_SDTNA = 0x39,
    /* Secure Data Verification Failed */
    UDS_NRC_SDTF = 0x3A,
    /* Certificate Verification Failed Invalid Time Period */
    UDS_NRC_CVFITP = 0x50,
    /* Certificate Verification Failed Invalid SIGnature */
    UDS_NRC_CVFISIG = 0x51,
    /* Certificate Verification Failed Invalid Chain of Trust */
    UDS_NRC_CVFICOT = 0x52,
    /* Certificate Verification Failed Invalid Type */
    UDS_NRC_CVFIT = 0x53,
    /* Certificate Verification Failed Invalid Format */
    UDS_NRC_CVFIF = 0x54,
    /* Certificate Verification Failed Invalid Content */
    UDS_NRC_CVFIC = 0x55,
    /* Certificate Verification Failed Invalid SCoPe */
    UDS_NRC_CVFISCP = 0x56,
    /* Certificate Verification Failed Invalid CERTificate(revoked) */
    UDS_NRC_CVFICERT = 0x57,
    /* Ownership Verification Failed */
    UDS_NRC_OVF = 0x58,
    /* Challenge Calculation Failed */
    UDS_NRC_CCF = 0x59,
    /* Setting Access Rights Failed */
    UDS_NRC_SARF = 0x5A,
    /* Session Key Creation / Derivation Failed */
    UDS_NRC_SKCDF = 0x5B,
    /* Configuration Data Usage Failed */
    UDS_NRC_CDUF = 0x5C,
    /* DeAuthentication Failed */
    UDS_NRC_DAF = 0x5D,
    /* Upload Download Not Accepted */
    UDS_NRC_UDNA = 0x70,
    /* Transfer Data Suspended */
    UDS_NRC_TDS = 0x71,
    /* General Programming Failure */
    UDS_NRC_GPF = 0x72,
    /* Wrong Block Sequence Counter */
    UDS_NRC_WBSC = 0x73,
    /* Request Correctly Received - Response Pending */
    UDS_NRC_RCRRP = 0x78,
    /* Sub Function Not Supported In Active Session */
    UDS_NRC_SFNSIAS = 0x7E,
    /* Service Not Supported In Active Session */
    UDS_NRC_SNSIAS = 0x7F,
    /* RPM Too High */
    UDS_NRC_RPMTH = 0x81,
    /* RPM Too Low */
    UDS_NRC_RPMTL = 0x82,
    /* Engine Is Running */
    UDS_NRC_EIR = 0x83,
    /* Engine Is Not Running */
    UDS_NRC_EINR = 0x84,
    /* Engine Run Time Too Low */
    UDS_NRC_ERTTL = 0x85,
    /* TEMPerature Too High */
    UDS_NRC_TEMPTH = 0x86,
    /* TEMPerature Too Low */
    UDS_NRC_TEMPTL = 0x87,
    /* Vehicle Speed Too High */
    UDS_NRC_VSTH = 0x88,
    /* Vehicle Speed Too Low */
    UDS_NRC_VSTL = 0x89,
    /* Throttle / Pedal Too High */
    UDS_NRC_TPTH = 0x8A,
    /* Throttle / Pedal Too Low */
    UDS_NRC_TPTL = 0x8B,
    /* Transmission Range Not In Neutral */
    UDS_NRC_TRNIN = 0x8C,
    /* Transmission Range Not In Gear */
    UDS_NRC_TRNIG = 0x8D,
    /* Brake Switch(es) Not Closed(brake pedal not pressed or not applied) */
    UDS_NRC_BSNC = 0x8F,
    /* Shifter Lever Not In Park */
    UDS_NRC_SLNIP = 0x90,
    /* Torque Converter Clutch Locked */
    UDS_NRC_TCCL = 0x91,
    /* Voltage Too High */
    UDS_NRC_VTH = 0x92,
    /* Voltage Too Low */
    UDS_NRC_VTL = 0x93,
    /* Resource Temporarily Not Available */
    UDS_NRC_RTNA = 0x94,

    /* User-defined, wait for response timeout */
    UDS_NRC_UDWFRT = 0xf0,
    /* User-defined, response not expected */
    UDS_NRC_UDRNE = 0xf1,
    /* User-defined, argument error */
    UDS_NRC_UDAE = 0xf2,

    /* User-defined, general error */
    UDS_NRC_UDGE = 0xff
} uds_nrc_t;

/* Lower 7 bits for sub-function (0111 1111) */
#define UDS_SUB_FUNCTION_MASK (0x7F)
/* Suppress positive response enable(1000 0000) */
#define UDS_SPR_ENABLE (0x80)
/* Suppress positive response disable(0000 0000) */
#define UDS_SPR_DISABLE (0x00)

/* UDS timeout configuration struct type */
typedef struct __UDS_TIMEOUT_CONFIG_T {
    /* Send timeout, in milliseconds */
    uint32_t send_timeout;
    /* Receive timeout, in milliseconds */
    uint32_t recv_timeout;
    /* After the client successfully sends a request,
       the time it waits for the ECU to respond cannot exceed this period, in milliseconds.
       The value of P2Client is usually slightly greater than P2Server
       to make sure the ECU has enough time to process the request and send back a response.*/
    // uint8_t uds_timeout_p2_client;
    /* After the client receive a negative response(NRC 0x78) from ecu,
       the time it keep waiting for next response cannot exceed this period, in milliseconds.
       NRC 0x78 means the ECU can't handle the request right now and needs more time. */
    // uint16_t uds_timeout_p2x_client;
    /* The interval at which client sends $3E service request to maintain a non-default session
       cannot exceed this period, in milliseconds.
       It defines the cycle at which the client sends TesterPresent requests. */
    // uint16_t uds_timeout_s3_client;
} uds_timeout_config_t;

/* UDS timer enum type */
// typedef enum __UDS_TIMER_T {
//     /* P2Client timer id for uds_timeout_p2_client */
//     UDS_TIMER_P2_CLIENT = 0,
//     /* P2*Client timer id for uds_timeout_p2x_client */
//     UDS_TIMER_P2X_CLIENT,
//     /* S3Client timer id for uds_timeout_s3_client */
//     UDS_TIMER_S3_CLIENT,
//     /* Number of timers */
//     UDS_TIMER_NUM
// } uds_timer_t;

/* UDS message structure type */
typedef struct __UDS_MSG_T {
    /* Service ID */
    uint8_t service_id;
    /* The first parameter of the service, for services with sub-functions, is the sub-function */
    uint8_t first_param;
    /* Negative response code for the service */
    uint8_t nrc;
    /* Valid data received by the TP layer */
    uint8_t* tp_data_buffer;
    /* The length of valid data received by the TP layer */
    uint32_t tp_data_size;
} uds_msg_t;

/* Create a UDS empty message of type uds_msg_t */
#define UDS_EMPTY_MSG() (uds_msg_t){.service_id = 0, .first_param = 0, .nrc = 0, .tp_data_buffer = NULL, .tp_data_size = 0}

/* UDS configuration structure type */
typedef struct __UDS_CONFIG_T {
    /* UDS timeout configuration */
    uds_timeout_config_t timeout_config;

    /* TWAI bitrate(bps) */
    uint32_t bitrate;
    /* TWAI ID for transmitting ISO-TP frames  */
    uint32_t tx_id;
    /* TWAI ID for receiving ISO-TP frames */
    uint32_t rx_id;
    /* TWAI ID for function addressing ISO-TP frames  */
    uint32_t func_id;

    /* Size of the transmit buffer (max message size to send) */
    uint32_t tx_buffer_size;
    /* Size of the receive buffer (max message size to receive) */
    uint32_t rx_buffer_size;
} uds_config_t;

/* UDS link structure type */
typedef struct __UDS_LINK_T {
    /* CAN wrapper handle */
    can_wrap_handle_t can_wrap;
    /* ISP-TP handle */
    esp_isotp_handle_t isotp_handle;

    /* Mutex for isotp */
    SemaphoreHandle_t mutex;

    /* Send timeout, in milliseconds */
    uint32_t send_timeout;
    /* Receive timeout, in milliseconds */
    uint32_t recv_timeout;

    /* TWAI bitrate(bps) */
    uint32_t bitrate;
    /* TWAI ID for transmitting ISO-TP frames  */
    uint32_t tx_id;
    /* TWAI ID for receiving ISO-TP frames */
    uint32_t rx_id;
    /* TWAI ID for function addressing ISO-TP frames  */
    uint32_t func_id;

    /* Transmit buffer */
    uint8_t *tx_buffer;
    /* Receive buffer */
    uint8_t *rx_buffer;
    /* Size of the transmit buffer */
    uint32_t tx_buffer_size;
    /* Size of the receive buffer */
    uint32_t rx_buffer_size;

    /* Amount of data to be flashed*/
    uint32_t flash_data_amount;
    /* Amount of data has Flashed */
    uint32_t flashed_data_amount;
} uds_link_t;
typedef uds_link_t *uds_handle_t;

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
