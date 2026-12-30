idf_component_register(SRCS "params.c" "params_nvs.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES nvs_flash)
