// SPDX-License-Identifier: CC0-1.0
// Network initialization and probe handling adapted from ESP-IDF captive_portal.
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <stdatomic.h>
#include "esp_random.h"
#include "bootloader_random.h"
#include "driver/i2s_std.h"
#include "esp_timer.h"
#include "lwip/sockets.h"
#include "mbedtls/platform_util.h"
#include <string.h>
#include "driver/gpio.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "dns_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define ACTION GPIO_NUM_17
#define PLUS GPIO_NUM_15
#define PORTAL_LIFETIME_MS (5 * 60 * 1000)
#define PORTAL_URL "http://192.168.4.1/"
extern const char ui_start[] asm("_binary_setup_html_start");
extern const char ui_end[] asm("_binary_setup_html_end");


// One password per setup window, never sent to the web page or console.
static char ap_key[11];
static i2s_chan_handle_t tx;
static atomic_int station;
static atomic_bool pending;
static wifi_config_t requested;
extern const unsigned char speech_start[] asm("_binary_digits_pcm_start");
extern const unsigned char speech_end[] asm("_binary_digits_pcm_end");
#define SPOKEN_BYTES 38400  // 1200 ms of 16 kHz, signed 16-bit mono
static void speak_key(void) {
    if (!tx || speech_end - speech_start != 10 * SPOKEN_BYTES) return;
    if (i2s_channel_enable(tx) != ESP_OK) return;
    for (int i = 0; i < 10; ++i) {
        const uint8_t *p = speech_start + (ap_key[i] - '0') * SPOKEN_BYTES;
        size_t out;
        if (i2s_channel_write(tx, p, SPOKEN_BYTES, &out, 1700) != ESP_OK) break;
    }
    vTaskDelay(pdMS_TO_TICKS(50));
    i2s_channel_disable(tx);
}
static void setup_audio(void) {
    i2s_chan_config_t ch = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    if (i2s_new_channel(&ch, &tx, NULL) != ESP_OK) return;
    i2s_std_config_t c = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = { .mclk = I2S_GPIO_UNUSED, .bclk = GPIO_NUM_7, .ws = GPIO_NUM_8, .dout = GPIO_NUM_9, .din = I2S_GPIO_UNUSED }
    };
    c.slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;
    if (i2s_channel_init_std_mode(tx, &c) != ESP_OK) { i2s_del_channel(tx); tx = NULL; }
}
static bool on_ap(httpd_req_t *req) {
    struct sockaddr_storage ip = {0};
    socklen_t len = sizeof(ip);
    if (getsockname(httpd_req_to_sockfd(req),(struct sockaddr*)&ip,&len) != 0) return false;
    if (ip.ss_family == AF_INET)
        return ((struct sockaddr_in*)&ip)->sin_addr.s_addr == inet_addr("192.168.4.1");
    if (ip.ss_family == AF_INET6) {
        const uint8_t *v = (const uint8_t*)&((struct sockaddr_in6*)&ip)->sin6_addr;
        static const uint8_t mapped[16] = {0,0,0,0,0,0,0,0,0,0,255,255,192,168,4,1};
        return memcmp(v,mapped,sizeof(mapped)) == 0;
    }
    return false;
}
static void station_event(void *arg, esp_event_base_t event, int32_t id, void *data) {
    (void)arg; (void)event; (void)data;
    if (id == IP_EVENT_STA_GOT_IP) atomic_store(&station, 2);
}
static int hex(char c) {
    if(c >= '0' && c <= '9') return c - '0';
    if(c >= 'a' && c <= 'f') return c - 'a' + 10;
    if(c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static bool field(const char *in, size_t n, uint8_t *out, size_t cap, size_t *used) {
    size_t pos = 0;
    for (size_t i = 0; i < n; ++i) {
        int c = (unsigned char)in[i];
        if(c == '+') c = ' ';
        else if(c == '%') {
            if(i + 2 >= n || hex(in[i+1]) < 0 || hex(in[i+2]) < 0) return false;
            c = (hex(in[i+1]) << 4) | hex(in[i+2]); i += 2;
        }
        if (c < 32 || c == 127 || pos >= cap) return false;
        out[pos++] = c;
    }
    *used = pos;
    return true;
}
static esp_err_t status_get(httpd_req_t *req) {
    if (!on_ap(req)) return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Setup hotspot only");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    int s = atomic_load(&station);
    return httpd_resp_sendstr(req, s == 2 ? "Connected to home Wi-Fi. Preview only: no download or settings saved."
        : s == 1 ? "Connecting. Refresh this page in a few seconds."
        : s == 3 ? "Could not connect. Return to Setup and try again." : "Ready. Return to Setup to enter Wi-Fi settings.");
}
static esp_err_t wifi_post(httpd_req_t *req) {
    char origin[40], type[60];
    if (!on_ap(req) || httpd_req_get_hdr_value_str(req,"Origin",origin,sizeof(origin)) != ESP_OK ||
        strcmp(origin,"http://192.168.4.1") ||
        httpd_req_get_hdr_value_str(req,"Content-Type",type,sizeof(type)) != ESP_OK ||
        strcmp(type,"application/x-www-form-urlencoded"))
        return httpd_resp_send_err(req,HTTPD_403_FORBIDDEN,"Open the setup page on Milo's hotspot.");
    if (req->content_len < 16 || req->content_len > 312 || atomic_load(&pending) || atomic_load(&station) == 1)
        return httpd_resp_send_err(req,HTTPD_400_BAD_REQUEST,"Invalid request or a connection test is already running.");
    char body[313] = {0};
    size_t have = 0;
    while (have < req->content_len) {
        int n = httpd_req_recv(req,body+have,req->content_len-have);
        if (n <= 0) break;
        have += n;
    }
    char *cut = strchr(body,'&');
    wifi_config_t next = {0};
    size_t sl = 0, pl = 0;
    bool ok = have == req->content_len && strlen(body) == have &&
        !strncmp(body,"ssid=",5) && cut && cut >= body+5 && !strncmp(cut,"&password=",10) &&
        !strchr(cut+1,'&') &&
        field(body+5,cut-(body+5),next.sta.ssid,sizeof(next.sta.ssid),&sl) && sl &&
        field(cut+10,strlen(cut+10),next.sta.password,sizeof(next.sta.password)-1,&pl) && pl >= 8;
    mbedtls_platform_zeroize(body,sizeof(body));
    if (ok) {
        next.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
        requested = next;
        atomic_store(&station,1);
        atomic_store(&pending,true);
    }
    mbedtls_platform_zeroize(&next,sizeof(next));
    if (!ok) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Enter a valid 2.4 GHz network name and WPA2/WPA3 password.");
    httpd_resp_set_status(req,"303 See Other");
    httpd_resp_set_hdr(req,"Location","/status");
    return httpd_resp_sendstr(req,"Testing the connection.");
}

static esp_err_t setup_get(httpd_req_t *req) {
    if (!on_ap(req)) return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Setup hotspot only");
    char host[40];
    if (httpd_req_get_hdr_value_str(req,"Host",host,sizeof(host)) != ESP_OK ||
        (strcmp(host,"192.168.4.1") && strcmp(host,"192.168.4.1:80"))) {
        httpd_resp_set_status(req,"302 Found");
        httpd_resp_set_hdr(req,"Location",PORTAL_URL);
        return httpd_resp_sendstr(req,"Open Milo Speak Setup");
    }
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; base-uri 'none'; form-action 'self'; frame-ancestors 'none'");
    return httpd_resp_send(req, ui_start, ui_end - ui_start);
}
static esp_err_t captive_redirect(httpd_req_t *req, httpd_err_code_t err) {
    if (!on_ap(req)) return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Setup hotspot only");
    if (req->method != HTTP_GET)
        return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Read-only setup preview");
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", PORTAL_URL);
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, "Open Milo Speak Setup", HTTPD_RESP_USE_STRLEN);
}
static void run_portal(esp_netif_t *ap) {
    uint8_t mac[6];
    ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP));
    wifi_config_t conf = { 0 };
    conf.ap.ssid_len = snprintf((char*)conf.ap.ssid, sizeof(conf.ap.ssid),
        "Milo-Setup-%02X%02X%02X", mac[3],mac[4],mac[5]);
    bootloader_random_enable();
    for (int i=0; i<10; ++i) {
        uint8_t n;
        do { esp_fill_random(&n, 1); } while(n >= 250);
        ap_key[i] = '0' + n % 10;
    }
    bootloader_random_disable();
    memcpy(conf.ap.password, ap_key, sizeof(ap_key));
    conf.ap.authmode = WIFI_AUTH_WPA3_PSK;
    conf.ap.pmf_cfg.capable = true; conf.ap.pmf_cfg.required = true; conf.ap.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    conf.ap.channel = 1;
    conf.ap.max_connection = 1;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &conf));
    ESP_ERROR_CHECK(esp_wifi_start());
    mbedtls_platform_zeroize(&conf,sizeof(conf));

    httpd_handle_t server = NULL;
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.lru_purge_enable = true;
    cfg.max_open_sockets = 4;
    cfg.recv_wait_timeout = 3;
    cfg.send_wait_timeout = 3;
    ESP_ERROR_CHECK(httpd_start(&server, &cfg));
    const httpd_uri_t root = { .uri = "/", .method = HTTP_GET, .handler = setup_get };
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &root));
    const httpd_uri_t wifi = { .uri = "/wifi", .method = HTTP_POST, .handler = wifi_post };
    const httpd_uri_t status = { .uri = "/status", .method = HTTP_GET, .handler = status_get };
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &wifi));
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &status));
    ESP_ERROR_CHECK(httpd_register_err_handler(server, HTTPD_404_NOT_FOUND, captive_redirect));
    dns_server_config_t dns = DNS_SERVER_CONFIG_SINGLE("*", "WIFI_AP_DEF");
    dns_server_handle_t names = start_dns_server(&dns);
    printf("Milo Setup ready. Press Plus to hear its password.\n");
    const int64_t end = esp_timer_get_time() + PORTAL_LIFETIME_MS * 1000LL;
    int64_t connect_deadline = 0;
    bool pressed = !gpio_get_level(PLUS);
    while (esp_timer_get_time() < end) {
        bool down = !gpio_get_level(PLUS);
        if (down && !pressed) {
            vTaskDelay(pdMS_TO_TICKS(30));
            if (!gpio_get_level(PLUS)) speak_key();
        }
        pressed = down;
        if (atomic_exchange(&pending,false)) {
            esp_wifi_disconnect();
            esp_err_t e=esp_wifi_set_mode(WIFI_MODE_APSTA);
            if (e == ESP_OK) e=esp_wifi_set_config(WIFI_IF_STA,&requested);
            mbedtls_platform_zeroize(&requested,sizeof(requested));
            if (e == ESP_OK) e=esp_wifi_connect();
            if (e == ESP_OK) connect_deadline=esp_timer_get_time()+25000000;
            else atomic_store(&station,3);
        }
        if (atomic_load(&station)==1 && connect_deadline && esp_timer_get_time()>connect_deadline) {
            esp_wifi_disconnect();
            atomic_store(&station,3);
        }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
    if (names) stop_dns_server(names);
    httpd_stop(server);
    ESP_ERROR_CHECK(esp_wifi_stop());
    mbedtls_platform_zeroize(ap_key,sizeof(ap_key));
    mbedtls_platform_zeroize(&requested,sizeof(requested));
    atomic_store(&pending,false); atomic_store(&station,0);
    (void)ap;
}
void app_main(void) {
    ESP_ERROR_CHECK(nvs_flash_init()); // Do not erase existing NVS on an error.
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_t *ap = esp_netif_create_default_wifi_ap();
    assert(ap);
    esp_netif_t *sta = esp_netif_create_default_wifi_sta();
    if (!sta || !ap) abort();
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,station_event,NULL));
    setup_audio();
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    const gpio_config_t input = {
        .pin_bit_mask = (1ull << ACTION) | (1ull << PLUS), .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE
    };
    ESP_ERROR_CHECK(gpio_config(&input));
    // On a dedicated first-boot image, open setup automatically for five minutes.
    run_portal(ap);
    for (;;) {
        while (!gpio_get_level(ACTION)) vTaskDelay(pdMS_TO_TICKS(25));
        unsigned ticks = 0;
        while (ticks < 40) {
            vTaskDelay(pdMS_TO_TICKS(25));
            ticks = gpio_get_level(ACTION) ? 0 : ticks + 1;
        }
        run_portal(ap);
    }
}


