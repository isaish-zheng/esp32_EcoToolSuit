set(src_dirs
        .
)

set(include_dirs
        .
)

set(requires
        esp_isotp
)

set(priv_requires
        utils
        can_wrap
)

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs}
        REQUIRES ${requires} PRIV_REQUIRES ${priv_requires})
