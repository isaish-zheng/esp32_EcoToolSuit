#ifndef __FAT_FS_H
#define __FAT_FS_H

#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <stdbool.h>

#include "esp_check.h"
#include "esp_vfs_fat.h"
#include "sdkconfig.h"
#include "ff.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Partition label */
#define FAT_FS_PARTITION_LABEL "storage"

/* Mount path for the partition */
#define FAT_FS_DISK_PATH "/disk"

/* Path for the system files */
#define FAT_FS_SYS_PATH FAT_FS_DISK_PATH "/System"

/* Path for the web files */
#define FAT_FS_WEB_PATH FAT_FS_SYS_PATH "/WebFiles"

/* Maximum number of files that can be open at the same time. */
#define FAT_FS_MAX_FILES (3)

/* Max length of a file path can have on storage, include NULL termination */
#define FAT_FS_FILE_PATH_MAX (ESP_VFS_PATH_MAX + CONFIG_FATFS_MAX_LFN)

/* If this option is enabled, the file system will be formatted if mounting fails. */
#define FAT_FS_FORMAT_IF_MOUNT_FAILED (1)

/* Initialize FAT filesystem */
esp_err_t fat_fs_init(void);
/*  Unmount FAT filesystem */
esp_err_t fat_fs_unmount(void);
/* Format the FAT filesystem */
esp_err_t fat_fs_format(void);

/* Check if a file or directory name is valid */
bool fs_is_valid_entry(const char* name);
/* Scan the root directory for invalid entries */
int fs_scan_root(uint32_t* invalid_count);

/* Create a directory */
int fs_create_folder(const char *path);
/* Check if a directory is empty */
bool fs_is_empty_folder(const char* path);
/* Delete a empty directory */
int fs_delete_folder(const char *path);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif

/****************EOF****************/
