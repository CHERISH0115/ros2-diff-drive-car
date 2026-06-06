#include "gps.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define GPS_BUFFER_SIZE 128
#define GPS_TIMEOUT_MS 2000

static gps_data_t gps_data;
static char gps_buffer[GPS_BUFFER_SIZE];
static uint8_t gps_buffer_idx = 0;

static float nmea_to_decimal(float nmea_coord, char dir);
static bool parse_gprmc(char *sentence);
static bool parse_gpgga(char *sentence);
static uint8_t calculate_checksum(char *sentence);

void gps_init(void)
{
    memset(&gps_data, 0, sizeof(gps_data_t));
    memset(gps_buffer, 0, GPS_BUFFER_SIZE);
    gps_buffer_idx = 0;
}

void gps_parse_byte(uint8_t byte)
{
    if (byte == '$') {
        gps_buffer_idx = 0;
        gps_buffer[gps_buffer_idx++] = byte;
    } else if (byte == '\n' || byte == '\r') {
        if (gps_buffer_idx > 0) {
            gps_buffer[gps_buffer_idx] = '\0';

            if (strncmp(gps_buffer, "$GPRMC", 6) == 0 ||
                strncmp(gps_buffer, "$GNRMC", 6) == 0) {
                parse_gprmc(gps_buffer);
            } else if (strncmp(gps_buffer, "$GPGGA", 6) == 0 ||
                       strncmp(gps_buffer, "$GNGGA", 6) == 0) {
                parse_gpgga(gps_buffer);
            }
            gps_buffer_idx = 0;
        }
    } else if (gps_buffer_idx < GPS_BUFFER_SIZE - 1) {
        gps_buffer[gps_buffer_idx++] = byte;
    }
}

gps_data_t* gps_get_data(void)
{
    return &gps_data;
}

bool gps_is_valid(void)
{
    extern uint32_t HAL_GetTick(void);
    uint32_t now = HAL_GetTick();
    return gps_data.fix_valid && (now - gps_data.last_update_ms < GPS_TIMEOUT_MS);
}

static float nmea_to_decimal(float nmea_coord, char dir)
{
    int degrees = (int)(nmea_coord / 100);
    float minutes = nmea_coord - (degrees * 100);
    float decimal = degrees + (minutes / 60.0f);

    if (dir == 'S' || dir == 'W') {
        decimal = -decimal;
    }
    return decimal;
}

static uint8_t calculate_checksum(char *sentence)
{
    uint8_t checksum = 0;
    for (int i = 1; sentence[i] != '*' && sentence[i] != '\0'; i++) {
        checksum ^= sentence[i];
    }
    return checksum;
}

static bool parse_gprmc(char *sentence)
{
    char *token;
    int field = 0;
    char time_str[16] = {0};
    char date_str[16] = {0};
    char lat_str[16] = {0};
    char lat_dir = 'N';
    char lon_str[16] = {0};
    char lon_dir = 'E';
    char speed_str[16] = {0};
    char course_str[16] = {0};
    char status = 'V';

    token = strtok(sentence, ",");
    while (token != NULL && field < 12) {
        switch (field) {
            case 1: strncpy(time_str, token, sizeof(time_str) - 1); break;
            case 2: status = token[0]; break;
            case 3: strncpy(lat_str, token, sizeof(lat_str) - 1); break;
            case 4: lat_dir = token[0]; break;
            case 5: strncpy(lon_str, token, sizeof(lon_str) - 1); break;
            case 6: lon_dir = token[0]; break;
            case 7: strncpy(speed_str, token, sizeof(speed_str) - 1); break;
            case 8: strncpy(course_str, token, sizeof(course_str) - 1); break;
            case 9: strncpy(date_str, token, sizeof(date_str) - 1); break;
        }
        token = strtok(NULL, ",");
        field++;
    }

    if (status == 'A') {
        gps_data.fix_valid = true;

        if (strlen(time_str) >= 6) {
            gps_data.hour = (time_str[0] - '0') * 10 + (time_str[1] - '0');
            gps_data.minute = (time_str[2] - '0') * 10 + (time_str[3] - '0');
            gps_data.second = (time_str[4] - '0') * 10 + (time_str[5] - '0');
        }

        if (strlen(date_str) >= 6) {
            gps_data.day = (date_str[0] - '0') * 10 + (date_str[1] - '0');
            gps_data.month = (date_str[2] - '0') * 10 + (date_str[3] - '0');
            gps_data.year = 2000 + (date_str[4] - '0') * 10 + (date_str[5] - '0');
        }

        if (strlen(lat_str) > 0) {
            float lat_raw = atof(lat_str);
            gps_data.latitude = nmea_to_decimal(lat_raw, lat_dir);
        }

        if (strlen(lon_str) > 0) {
            float lon_raw = atof(lon_str);
            gps_data.longitude = nmea_to_decimal(lon_raw, lon_dir);
        }

        if (strlen(speed_str) > 0) {
            gps_data.speed_kmh = atof(speed_str) * 1.852f;
        }

        if (strlen(course_str) > 0) {
            gps_data.course = atof(course_str);
        }

        extern uint32_t HAL_GetTick(void);
        gps_data.last_update_ms = HAL_GetTick();
        return true;
    } else {
        gps_data.fix_valid = false;
    }
    return false;
}

static bool parse_gpgga(char *sentence)
{
    char *token;
    int field = 0;
    char lat_str[16] = {0};
    char lat_dir = 'N';
    char lon_str[16] = {0};
    char lon_dir = 'E';
    char alt_str[16] = {0};
    char sat_str[8] = {0};
    int fix_quality = 0;

    token = strtok(sentence, ",");
    while (token != NULL && field < 15) {
        switch (field) {
            case 2: strncpy(lat_str, token, sizeof(lat_str) - 1); break;
            case 3: lat_dir = token[0]; break;
            case 4: strncpy(lon_str, token, sizeof(lon_str) - 1); break;
            case 5: lon_dir = token[0]; break;
            case 6: fix_quality = atoi(token); break;
            case 7: strncpy(sat_str, token, sizeof(sat_str) - 1); break;
            case 9: strncpy(alt_str, token, sizeof(alt_str) - 1); break;
        }
        token = strtok(NULL, ",");
        field++;
    }

    if (fix_quality > 0) {
        if (strlen(lat_str) > 0) {
            float lat_raw = atof(lat_str);
            gps_data.latitude = nmea_to_decimal(lat_raw, lat_dir);
        }

        if (strlen(lon_str) > 0) {
            float lon_raw = atof(lon_str);
            gps_data.longitude = nmea_to_decimal(lon_raw, lon_dir);
        }

        if (strlen(alt_str) > 0) {
            gps_data.altitude = atof(alt_str);
        }

        if (strlen(sat_str) > 0) {
            gps_data.satellites = atoi(sat_str);
        }

        return true;
    }
    return false;
}



