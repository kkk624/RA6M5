#include <stdio.h>
#include "esp_connect.h"

void app_main(void)
{

    esp_connect_init();

    esp_connect_cloud_init();
}
