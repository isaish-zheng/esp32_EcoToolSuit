#include "fat_fs.h"

/* Logging tag */
static const char* TAG = "fat_fs";

/* Handle of the wear levelling library instance */
wl_handle_t s_wl_handle = WL_INVALID_HANDLE;

/**
 * @brief Initialize FAT filesystem
 * @param
 * @retval A value of type esp_err_t
 * @note
 */
esp_err_t fat_fs_init(void) {
    ESP_LOGI(TAG, "Mounting FAT filesystem");
    esp_err_t ret = ESP_OK;
    // To mount device we need name of device partition, define base_path
    // and allow format partition in case if it is new one and was not formatted before

    ESP_LOGI(TAG, "FATFS use internal flash");
    const esp_vfs_fat_mount_config_t mount_config = {
#if FAT_FS_FORMAT_IF_MOUNT_FAILED
        .format_if_mount_failed = true,
        .allocation_unit_size = CONFIG_WL_SECTOR_SIZE,
#endif
        .max_files = FAT_FS_MAX_FILES};
    ret = esp_vfs_fat_spiflash_mount_rw_wl(FAT_FS_DISK_PATH, FAT_FS_PARTITION_LABEL, &mount_config, &s_wl_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to mount FATFS (%s)", esp_err_to_name(ret));
        return ret;
    }

    return ret;
}

/**
 * @brief Unmount FAT filesystem
 * @param
 * @retval A value of type esp_err_t
 * @note Should be called after fat_fs_init
 */
esp_err_t fat_fs_unmount(void) {
    return esp_vfs_fat_spiflash_unmount_rw_wl(FAT_FS_DISK_PATH, s_wl_handle);
}

/**
 * @brief Format the FAT filesystem
 * @param
 * @retval A value of type esp_err_t
 * @note Should be called after fat_fs_init
 */
esp_err_t fat_fs_format(void) {
    return esp_vfs_fat_spiflash_format_rw_wl(FAT_FS_DISK_PATH, FAT_FS_PARTITION_LABEL);
}


/**
 * @brief Check if a file or directory name is valid
 * @param [in] name: File or directory name
 * @retval True if the name is valid, false otherwise
 * @note
 */
bool fs_is_valid_entry(const char* name) {
    if (!name) {
        return false;
    }

    bool is_valid = true;
    while (*name) {
        if (*name == '?') {
            is_valid = false;
            break;
        }

        name++;
        continue;
    }

    return is_valid;
}

/**
 * @brief Scan the root directory for invalid entries
 * @param [out] invalid_count: Pointer to store the count of invalid entries
 * @retval 0: ok, -1: invalid parameter, -2: failed to open root directory
 * @note
 */
int fs_scan_root(uint32_t* invalid_count) {
    if (!invalid_count) {
        return -1;
    }

    DIR* dir = opendir(FAT_FS_DISK_PATH);
    if (!dir) {
        return -2;
    }

    uint32_t count = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if(!fs_is_valid_entry(entry->d_name)) {
            count++;
        }
    }
    closedir(dir);

    *invalid_count = count;
    return 0;
}

/**
 * @brief Create a directory 
 * @param [in] path: File path, like "/disk/dir/"
 * @retval 0: created, -1: failed
 * @note
 */
int fs_create_folder(const char *path) {
    int ret = mkdir(path, 0755);
    if (ret == 0) {
        return 0;
    } else {
        return -1;
    }
}

/**
 * @brief Check if a directory is empty
 * @param [in] path: File path, like "/disk/dir/"
 * @retval True if the directory is empty, false otherwise
 * @note
 */
bool fs_is_empty_folder(const char* path) {
    DIR* dir = opendir(path);
    if (!dir) {
        return false;
    }

    bool empty = true;
    struct dirent* entry;

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        empty = false;
        break;
    }

    closedir(dir);
    return empty;
}

/**
 * @brief Delete a empty directory 
 * @param [in] path: File path, like "/disk/dir/"
 * @retval 0: deleted, -1: not found, -2: not empty, -3: failed
 * @note
 */
int fs_delete_folder(const char *path) {
    DIR *dir = opendir(path);
    if (!dir) {
        return -1;
    }

    if (!fs_is_empty_folder(path)) {
        return -2;
    }

    int ret = rmdir(path);
    if (ret == 0) {
        return 0;
    } else {
        return -3;
    }
}

/****************EOF****************/
