#include "task.h"


static QueueHandle_t s_fbq;    // latest-only queue
static SemaphoreHandle_t s_cam_mtx = NULL;
static volatile bool g_pause_capture = false;
extern camera_config_t camera_config; 




static inline void flush_frame_queue() {
  camera_fb_t* old = NULL;
  while (xQueueReceive(s_fbq, &old, 0) == pdTRUE) {
    esp_camera_fb_return(old);
  }
}


void rots_init(){
  s_fbq = xQueueCreate(1, sizeof(camera_fb_t*)); // latest-only

  // pin ไป core 1 เพื่อลดชนกับ Wi-Fi
  xTaskCreatePinnedToCore(capture_task, "cap", 8192, NULL, 4, NULL, 1);

}


void capture_task(void*){
  sensor_t *s = esp_camera_sensor_get();
  if (s) s->set_quality(s, camera_config.jpeg_quality);

  for(;;){
    if (g_pause_capture) { vTaskDelay(1); continue; }


    camera_fb_t *fb = esp_camera_fb_get();   // ไม่ต้องล็อก s_cam_mtx


    if (!fb) { vTaskDelay(1); continue; }

    camera_fb_t* old = NULL;
    if (xQueueReceive(s_fbq, &old, 0) == pdTRUE) {
      esp_camera_fb_return(old);            // ไม่ต้องล็อก s_cam_mtx
    }
    xQueueSend(s_fbq, &fb, 0);
  }
}


