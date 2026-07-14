#include <stdio.h>
#include "esp_log.h"
#include "hal/gpio_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "freertos/queue.h"
#include "driver/i2c_types.h"
#include "driver/i2c_master.h"
#include "u8g2.h"

#define GPIO_INPUT_PIN 4
#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 22
#define DEBOUNCE_TIME_MS 200


i2c_master_bus_handle_t i2c_bus_handle;
i2c_master_dev_handle_t i2c_oled_handle;
static uint8_t u8g2_esp32_i2c_byte_cb(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr);

//QueueHandle_t button_queue = NULL;

void app_main(void)
{
    i2c_master_bus_config_t i2c_config = {
        .i2c_port = -1,
        .sda_io_num = I2C_SDA_PIN,
        .scl_io_num = I2C_SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .intr_priority = 0,
    };
    i2c_new_master_bus(&i2c_config, &i2c_bus_handle);
    
    esp_log_level_set("i2c.master", ESP_LOG_NONE); // Отключаем логирование драйвера I2C для чистоты вывода

    for (int i = 0x08; i <= 0x77; i++)
    {
        if (i2c_master_probe(i2c_bus_handle, i, 10) == ESP_OK)
        {
            printf("Устройство найдено. Адрес: 0x%02X\n", i);
        }
       // else printf("no device found\n");
    }

    i2c_device_config_t i2c_oled = {
        .dev_addr_length = I2C_ADDR_BIT_7,
        .device_address = 0x3C,
        .scl_speed_hz = 100000,
        .scl_wait_us = 0,
        .flags.disable_ack_check = 0, // Включаем проверку ACK
    };

    
    i2c_master_bus_add_device(i2c_bus_handle, &i2c_oled, &i2c_oled_handle);
 /*   
    uint8_t oled_data[] = {0x00, 0x8D, 0x14, 0xAF, 0x20, 0x00};
    i2c_master_transmit(i2c_oled_handle, oled_data, sizeof(oled_data), 10);

    uint8_t oled_clear[128 * 8 + 1] = {0x40};
    i2c_master_transmit(i2c_oled_handle, oled_clear, sizeof(oled_clear), 1000);

    uint8_t oled_cursor_colomn[] = {0x00, 0x21, 0x00, 0x7F};
    uint8_t oled_cursor_page[] = {0x00, 0x22, 0x00, 0x00};
    i2c_master_transmit(i2c_oled_handle, oled_cursor_colomn, sizeof(oled_cursor_colomn), 1000);
    i2c_master_transmit(i2c_oled_handle, oled_cursor_page, sizeof(oled_cursor_page), 1000);

    uint8_t oled_K[] = {0x40, 0x7F, 0x08, 0x14, 0x22, 0x41, 0x00};
    i2c_master_transmit(i2c_oled_handle, oled_K, sizeof(oled_K), 1000);

    uint8_t oled_I[] = {0x40, 0x41, 0x41, 0x7F, 0x41, 0x41, 0x00};
    i2c_master_transmit(i2c_oled_handle, oled_I, sizeof(oled_I), 1000);

    uint8_t oled_R[] = {0x40, 0x7F, 0x09, 0x19, 0x26, 0x40, 0x00};
    i2c_master_transmit(i2c_oled_handle, oled_R, sizeof(oled_R), 1000);
    i2c_master_transmit(i2c_oled_handle, oled_I, sizeof(oled_I), 1000);

    uint8_t oled_L[] = {0x40, 0x7F, 0x40, 0x40, 0x40, 0x40, 0x00};
    i2c_master_transmit(i2c_oled_handle, oled_L, sizeof(oled_L), 1000);
    i2c_master_transmit(i2c_oled_handle, oled_L, sizeof(oled_L), 1000);
*/ 
    u8g2_t u8g2;
    u8g2_Setup_ssd1306_i2c_128x64_noname_f(&u8g2, U8G2_R0, u8g2_esp32_i2c_byte_cb, u8x8_dummy_cb);

    u8g2_InitDisplay(&u8g2);
    u8g2_SetPowerSave(&u8g2, 0);
    u8g2_ClearBuffer(&u8g2);
    u8g2_SetFont(&u8g2, u8g2_font_ncenB08_tr);
    u8g2_DrawStr(&u8g2, 10, 12, "KIRILL");
    u8g2_DrawStr(&u8g2, 10, 28, "05.06.2000");
    u8g2_SendBuffer(&u8g2);

    while(1){
       vTaskDelay(1000/portTICK_PERIOD_MS);
    }
}
   

static uint8_t u8g2_esp32_i2c_byte_cb(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
    static uint8_t buffer[128 * 8 + 1]; // Буфер для данных, который будет отправляться на OLED
    static uint32_t buf_idx = 0; // Индекс для заполнения буфера
    

    switch (msg) {
    case U8X8_MSG_BYTE_SEND:{
        uint8_t *data = (uint8_t *)arg_ptr;
        for (uint8_t i = 0; i < arg_int; i++){
            if (buf_idx < sizeof(buffer)){
                buffer[buf_idx++] = data[i];
            }
        }
        break;
    }
    case U8X8_MSG_BYTE_END_TRANSFER:{
        i2c_master_transmit(i2c_oled_handle, buffer, buf_idx, 1000);
        buf_idx = 0; // Сброс индекса при начале новой передачи
        break;
    }
    default:
        break;
    }

    return 1; // Возвращаем 1 для успешной обработки сообщения
}

