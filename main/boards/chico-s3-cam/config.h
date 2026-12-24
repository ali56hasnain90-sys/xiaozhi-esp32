#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

// Audio I2S (INMP441 Mic + MAX98357A Speaker Shared Bus)
#define AUDIO_INPUT_SAMPLE_RATE  16000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000
#define AUDIO_I2S_GPIO_MCLK      GPIO_NUM_NC
#define AUDIO_I2S_GPIO_BCLK      GPIO_NUM_1
#define AUDIO_I2S_GPIO_WS        GPIO_NUM_2
#define AUDIO_I2S_GPIO_DIN       GPIO_NUM_14
#define AUDIO_I2S_GPIO_DOUT      GPIO_NUM_14

// 1.8" SPI TFT Display (ST7735 - 160x128)
#define DISPLAY_SPI_HOST         SPI2_HOST
#define DISPLAY_SPI_SCLK_PIN     GPIO_NUM_21
#define DISPLAY_SPI_MOSI_PIN     GPIO_NUM_47
#define DISPLAY_SPI_CS_PIN       GPIO_NUM_48
#define DISPLAY_DC_PIN           GPIO_NUM_41
#define DISPLAY_RST_PIN          GPIO_NUM_42
#define DISPLAY_BACKLIGHT_PIN    GPIO_NUM_NC
#define DISPLAY_WIDTH            160
#define DISPLAY_HEIGHT           128
#define DISPLAY_OFFSET_X         0
#define DISPLAY_OFFSET_Y         0

// UART Bridge to Board B (ESP32-S3 DevKit Body)
#define BODY_UART_NUM            UART_NUM_1
#define BODY_UART_TX_PIN         GPIO_NUM_43
#define BODY_UART_RX_PIN         GPIO_NUM_44
#define BODY_UART_BAUD           115200

// Boot Button
#define BOOT_BUTTON_GPIO         GPIO_NUM_0

#endif // _BOARD_CONFIG_H_
