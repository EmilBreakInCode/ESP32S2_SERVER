idf_component_register(
  SRCS
    "main.c"
    "usb_cdc_init.c"
    "wifi_manager.c"
    "web_portal.c"
    "mqtt_manager.c"
    "mqtt_bridge.c"
    "espnow_manager.c"
    "device_registry.c"
    "app_nvs.c"
    "factory_reset.c"
    "internal_device.c"
    "device_json_builder.c"
   

  INCLUDE_DIRS 
    "include"

  EMBED_FILES 
    "web/index.html" 
    "web/app.js" 
    "web/style.css"

  REQUIRES
    esp_tinyusb
    tinyusb
    driver
    esp_http_server
    esp_wifi
    esp_netif
    esp_event
    nvs_flash
    mqtt
    json
    esp_timer
)
