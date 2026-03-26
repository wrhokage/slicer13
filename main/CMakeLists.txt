idf_component_register(
    SRCS
        "main.c"
        "ui/screens/screen_startup.c"
        "ui/screens/screen_menu.c"
        "ui/screens/screen_diagnostics.c"
        "ui/screens/screen_operate.c"
        "rumba_comms.c"   # <-- Added our new comms file
        "rumba_uart.c"    # <-- Added our new UART file
    INCLUDE_DIRS
        "."
        "ui"
)

# Keep your LVGL properties exactly as they were
idf_component_get_property(LVGL_LIB lvgl__lvgl COMPONENT_LIB)
target_compile_options(
    ${LVGL_LIB}
    PRIVATE
        -DLV_LVGL_H_INCLUDE_SIMPLE
)