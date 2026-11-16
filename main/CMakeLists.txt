set(src_dirs
        .
        ./eco_flash
        ./http_server
        ./remote_log
        ./fs
        ./usb
        ./lvgl_port
        ./ui
        ./btn
        ./led
        ./sdoc
        ./can_bridge
)

set(include_dirs
        .
        ./eco_flash
        ./http_server
        ./remote_log
        ./fs
        ./usb
        ./lvgl_port
        ./ui
        ./btn
        ./led
        ./sdoc
        ./can_bridge
)

set(requires
        espcoredump
        esp_driver_twai
        esp_timer
        esp_ringbuf
        esp_http_server
        log_router
        lvgl
        canopennode

        encrypt
        nvs_opt
        utils
        can_wrap
        srecord
        udsc
        ccpc
        wifi_ctrl
)

set(embed_files
        "../WebFiles/favicon.ico"
        "../WebFiles/home.html"
        "../WebFiles/home_styles.css"
        "../WebFiles/home_scripts.js"

        "../WebFiles/settings/settings.html"
        "../WebFiles/settings/settings_styles.css"
        "../WebFiles/settings/settings_scripts.js"

        "../WebFiles/filemanager/fm_list.html"
        "../WebFiles/filemanager/fm_list_styles.css"
        "../WebFiles/filemanager/fm_list_scripts.js"
        "../WebFiles/filemanager/fm_upload.html"
        "../WebFiles/filemanager/fm_upload_styles.css"
        "../WebFiles/filemanager/fm_upload_scripts.js"
)

if (CONFIG_CO_SDO_CLIENT)
    list(APPEND src_dirs "./sdoc/co")
    list(APPEND include_dirs "./sdoc/co")
else ()
    list(APPEND src_dirs "./sdoc/simple")
    list(APPEND include_dirs "./sdoc/simple")
endif ()

idf_component_register(
        SRC_DIRS ${src_dirs}
        INCLUDE_DIRS ${include_dirs}
        REQUIRES ${requires}
        EMBED_FILES ${embed_files}
)