#ifndef HUAWEI_IOT_H
#define HUAWEI_IOT_H

#include <stdint.h>
#include <stdbool.h>

#define WIFI_SSID      "XXT"
#define WIFI_PASSWORD  "123456789"

#define MQTT_HOST      "6c56a46926.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define MQTT_PORT      8883
#define MQTT_CLIENT_ID "6a200d927f2e6c302f774cd5_esp001_0_0_2026070311"
#define MQTT_USERNAME  "6a200d927f2e6c302f774cd5_esp001"
#define MQTT_PASSWORD  "ae9bb5a5462957801526b63b1fe089b8f9c098776edb6a61696ba09f3937038b"

#define PROPERTY_REPORT_TOPIC "$oc/devices/6a200d927f2e6c302f774cd5_esp001/sys/properties/report"

#define HUAWEI_SERVICE_ID "health_monitor"

typedef struct {
    float temperature;
    int   heart_rate;
    int   spo2;
    int   fall_detected;
    int   static_time;
    char  alarm_msg[32];
} health_data_t;

void huawei_iot_init(void);

bool huawei_iot_report_health(const health_data_t *data);

bool huawei_iot_is_connected(void);

void huawei_iot_loop(void);

#endif
