#ifndef __GPS_H
#define __GPS_H

#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float latitude;
    float longitude;
    float altitude;
    float speed_kmh;
    float course;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t day;
    uint8_t month;
    uint16_t year;
    uint8_t satellites;
    bool fix_valid;
    uint32_t last_update_ms;
} gps_data_t;

void gps_init(void);
void gps_parse_byte(uint8_t byte);
gps_data_t* gps_get_data(void);
bool gps_is_valid(void);

#endif
