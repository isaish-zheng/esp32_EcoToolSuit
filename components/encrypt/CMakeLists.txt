# 注册组件
idf_component_register()

# 设置组件名称
set(COMPONENT_NAME encrypt)

# 添加预编译静态库
add_library(${COMPONENT_NAME}_prebuilt STATIC IMPORTED)
set_target_properties(${COMPONENT_NAME}_prebuilt PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/libencrypt.a"
)

# 包含头文件
target_include_directories(${COMPONENT_NAME}_prebuilt INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

# 将预编译的静态库作为接口依赖链接到当前组件库目标
target_link_libraries(${COMPONENT_LIB} INTERFACE ${COMPONENT_NAME}_prebuilt)
