# Source files
set(SOURCES
    "./main.c"
    "./audio_player.c"
    "./hardeware_driver/bsp_board.c"
    "./speech_det_driver/mic_speech.c"
    "./tca9555_driver/tca9555_driver.c"
)

# Include directories
set(INCLUDE_DIRS
    "."
    "./hardeware_driver"
    "./speech_det_driver"
    "./tca9555_driver"
)

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS ${INCLUDE_DIRS}
)