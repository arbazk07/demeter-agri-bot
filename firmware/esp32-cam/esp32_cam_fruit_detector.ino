#include "esp_camera.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// CAMERA PINS (AI-THINKER)
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.begin(115200); // Sends 'R' on Pin 1 (TX)

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_RGB565; 
  config.frame_size = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;
  config.fb_count = 1;

  if (esp_camera_init(&config) != ESP_OK) return;
  
  sensor_t * s = esp_camera_sensor_get();
  s->set_wb_mode(s, 0); 
}

void loop() {
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) return;

  long totalR = 0, totalG = 0, totalB = 0;
  int pixelCount = 0;
  int centerX = fb->width / 2;
  int centerY = fb->height / 2;

  // Scan Center 20x20
  for (int y = centerY - 10; y < centerY + 10; y++) {
    for (int x = centerX - 10; x < centerX + 10; x++) {
      int index = (y * fb->width + x) * 2;
      uint16_t pixel = (fb->buf[index] << 8) | fb->buf[index + 1];
      uint8_t r = ((pixel >> 11) & 0x1F) * 8;
      uint8_t g = ((pixel >> 5) & 0x3F) * 4;
      uint8_t b = (pixel & 0x1F) * 8;
      totalR += r; totalG += g; totalB += b;
      pixelCount++;
    }
  }
  esp_camera_fb_return(fb);

  int r = totalR / pixelCount;
  int g = totalG / pixelCount;
  int b = totalB / pixelCount;

  // STRICT ROTTEN LOGIC (Yellow/Brown but NOT White)
  if (r > 60 && g > 50 && b < (r * 0.7)) {
    Serial.write('R'); // Send Signal
    delay(5000);       // Wait to avoid spam
  }
  
  delay(200);
}