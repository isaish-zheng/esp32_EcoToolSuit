set(src_dirs
        .
)

set(include_dirs
        .
)

set(requires
        esp_wifi
)

set(priv_requires
        nvs_opt
)

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs}
        REQUIRES ${requires} PRIV_REQUIRES ${priv_requires})
