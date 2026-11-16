#ifndef __USB_CALLBACK_H
#define __USB_CALLBACK_H

#include "diskio.h"
#include "tinyusb.h"

#include "esp_log.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Set (1) if the device is self-powered and does not draw power from USB VBUS.
 * If this option is enabled, must config IO correctly.
*/
#define CONFIG_SELF_POWERED_DEVICE (0)

#if CONFIG_SELF_POWERED_DEVICE
/**
 * Connect VBUS to a voltage comparator chip/circuit that can detect
 * the thresholds (4.35 V and 4.75 V) and output a 3.3 V logic level
 * to the ESP32-S3, indicating whether VBUS is valid. Range 0 48 if IDF_TARGET_ESP32S3
 */
#define CONFIG_VBUS_MONITOR_IO (2)
#endif

void usb_msc_init(void);

void tud_mount_cb(void);
void tud_umount_cb(void);
void tud_suspend_cb(bool remote_wakeup_en);
void tud_resume_cb(void);
void tud_msc_write10_complete_cb(uint8_t lun);
void tud_msc_inquiry_cb(uint8_t lun, uint8_t vendor_id[8], uint8_t product_id[16], uint8_t product_rev[4]);
bool tud_msc_test_unit_ready_cb(uint8_t lun);
void tud_msc_capacity_cb(uint8_t lun, uint32_t* block_count, uint16_t* block_size);
bool tud_msc_is_writable_cb(uint8_t lun);
bool tud_msc_start_stop_cb(uint8_t lun, uint8_t power_condition, bool start, bool load_eject);
int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void* buffer, uint32_t bufsize);
int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t* buffer, uint32_t bufsize);
int32_t tud_msc_scsi_cb(uint8_t lun, uint8_t const scsi_cmd[16], void* buffer, uint16_t bufsize);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif