#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_common.h"
#include "uart.h"
#include "esp_wifi.h"
#include "esp_sta.h"

#include "lwip/sockets.h"
#include "lwip/tcp.h"
#include "lwip/netdb.h"
#include "lwip/inet.h"

#define UART_BAUDRATE 115200

#define SSID "WIFI_ADI"
#define PASS "SIFRE"

#define SERVER  "LAN_IP"
#define PORT    8000

// WiFi bağlantı durumu için flag
volatile uint8_t wifi_connected = 0;

uint32_t user_rf_cal_sector_set(void) {
    return 0x3FB;
}

void send_request(void) {
    const char *server_ip = SERVER;
    const char *endpoint = "/esp8266";
    char request[512];

    // Socket oluştur
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        printf("[HATA]: Soket oluşturulamadı.\n");
        return;
    }


    struct sockaddr_in server_address;
    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    server_address.sin_addr.s_addr = inet_addr(server_ip);

    printf("[INFO]: %s:%d adresine bağlanılıyor...\n", server_ip, PORT);

    if (connect(socket_fd, (struct sockaddr*)&server_address, sizeof(server_address)) == 0) {
        printf("[INFO]: Sunucuya bağlandı!\n");

        // Request oluştur
        snprintf(request, sizeof(request),
                 "GET %s HTTP/1.1\r\n"
                 "Host: %s\r\n"
                 "Connection: close\r\n\r\n", endpoint, server_ip);

        write(socket_fd, request, strlen(request));
        printf("[INFO]: İstek gönderildi.\n");

        // Yanıtı oku
        char buf[128];
        int len;
        printf("[INFO]: Sunucu yanıtını bekliyorum...\n");
        while ((len = read(socket_fd, buf, sizeof(buf) - 1)) > 0) {
            buf[len] = 0;
            printf("%s", buf);
        }
        printf("\n[INFO]: Yanıt alındı.\n");
    } else {
        printf("[HATA]: Bağlantı kurulamadı! (Sunucu %s:%d ulaşılabilir değil)\n", server_ip, PORT);
    }

    close(socket_fd);
}

void wifi_connect(System_Event_t *event) {
    if (event->event_id == EVENT_STAMODE_GOT_IP) {
        // IP adresini doğru yazdır
        printf("[INFO]: IP Adresi atandı: " IPSTR "\n",
               IP2STR(&event->event_info.got_ip.ip));
        wifi_connected = 1;
    } else if (event->event_id == EVENT_STAMODE_DISCONNECTED) {
        printf("[INFO]: Bağlantı düştü.\n");
        wifi_connected = 0;
    } else if (event->event_id == EVENT_STAMODE_CONNECTED) {
        printf("[INFO]: WiFi'ye bağlandı.\n");
    }
}

void app_main(void *pvParameters) {
    printf("SDK: %s\n", system_get_sdk_version());
    wifi_set_opmode(STATION_MODE);

    struct station_config station_config;
    memset(&station_config, 0, sizeof(station_config));

    strcpy(station_config.ssid, SSID);
    strcpy(station_config.password, PASS);

    wifi_station_set_config(&station_config);
    wifi_station_set_auto_connect(1);
    wifi_set_event_handler_cb(wifi_connect);
    wifi_station_connect();

    // WiFi bağlantısı için bekle
    printf("[INFO]: WiFi bağlantısı bekleniyor...\n");
    while (!wifi_connected) {
        vTaskDelay(500 / portTICK_RATE_MS);
    }

    printf("[INFO]: WiFi bağlantısı kuruldu, istekler başlatılıyor...\n");

    while (1) {
        if (wifi_connected) {
            printf("\n[INFO]: HTTP istegi gonderiliyor...\n");
            send_request();
        } else {
            printf("[UYARI]: WiFi baglantisi yok, bekleniyor...\n");
        }
        vTaskDelay(10000 / portTICK_RATE_MS);
    }
}

void user_init(void) {
    UART_SetBaudrate(UART0, UART_BAUDRATE);
    vTaskDelay(100 / portTICK_RATE_MS);

    printf("[INFO]: UART başlatıldı.\n");
    xTaskCreate(app_main, (const signed char *)"IoT on Air", 2048, NULL, 2, NULL);
}
