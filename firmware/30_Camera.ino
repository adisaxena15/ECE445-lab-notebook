static bool validCameraFrame(const camera_fb_t *fb) {
    return fb && fb->buf && fb->width == CAMERA_WIDTH &&
           fb->height == CAMERA_HEIGHT && fb->format == PIXFORMAT_GRAYSCALE &&
           fb->len == CAMERA_BYTES;
}
static bool initCamera() {
    if (!psramFound()) { Serial.println("ERROR: OPI PSRAM not detected"); return false; }
    camera_config_t config = {};
    config.ledc_channel = LEDC_CHANNEL_0; config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = PIN_CAM_D0; config.pin_d1 = PIN_CAM_D1;
    config.pin_d2 = PIN_CAM_D2; config.pin_d3 = PIN_CAM_D3;
    config.pin_d4 = PIN_CAM_D4; config.pin_d5 = PIN_CAM_D5;
    config.pin_d6 = PIN_CAM_D6; config.pin_d7 = PIN_CAM_D7;
    config.pin_xclk = PIN_CAM_XCLK; config.pin_pclk = PIN_CAM_PCLK;
    config.pin_vsync = PIN_CAM_VSYNC; config.pin_href = PIN_CAM_HREF;
    config.pin_sccb_sda = -1; config.pin_sccb_scl = -1;
    config.sccb_i2c_port = 0;
    config.pin_pwdn = -1; config.pin_reset = -1;
    config.xclk_freq_hz = CAMERA_XCLK_HZ;
    config.pixel_format = PIXFORMAT_GRAYSCALE;
    config.frame_size = FRAMESIZE_QVGA;
    config.fb_count = CAMERA_FB_COUNT;
    config.grab_mode = CAMERA_FB_COUNT > 1 ? CAMERA_GRAB_LATEST : CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) { Serial.printf("Camera init failed: 0x%x\n", (unsigned)err); return false; }
    sensor_t *sensor = esp_camera_sensor_get();
    if (!sensor || sensor->id.PID != 0x76) {
        Serial.println("ERROR: OV7670 PID 0x76 not detected");
        esp_camera_deinit(); return false;
    }
    Serial.printf("Camera PID: 0x%02X VER: 0x%02X\n", sensor->id.PID, sensor->id.VER);
    if (sensor->set_pixformat(sensor, PIXFORMAT_GRAYSCALE) != 0 ||
        sensor->set_framesize(sensor, FRAMESIZE_QVGA) != 0) {
        Serial.println("ERROR: grayscale/QVGA configuration failed");
        esp_camera_deinit(); return false;
    }
    delay(150);
    for (int attempt = 1; attempt <= 8; ++attempt) {
        camera_fb_t *fb = esp_camera_fb_get();
        bool valid = validCameraFrame(fb);
        if (fb) {
            Serial.printf("Test frame %d: %ux%u, %u bytes, format=%d\n",
                          attempt, fb->width, fb->height, (unsigned)fb->len, (int)fb->format);
            if (!valid) invalidFrames = invalidFrames + 1;
            esp_camera_fb_return(fb);
        } else { captureFailures = captureFailures + 1; Serial.printf("Capture attempt %d failed\n", attempt); }
        if (valid) { Serial.println("CAMERA FRAME CAPTURE SUCCESS: 320x240, 76800 bytes"); return true; }
        delay(150);
    }
    Serial.println("ERROR: no valid grayscale frame; inspect FB-SIZE and camera timing");
    esp_camera_deinit(); return false;
}

static bool claimStream() {
    bool claimed = false;

    portENTER_CRITICAL(&streamMux);

    if (!streamActive) {
        streamActive = true;
        claimed = true;
    }

    portEXIT_CRITICAL(&streamMux);

    return claimed;
}

static void releaseStream() {
    portENTER_CRITICAL(&streamMux);

    streamActive = false;

    portEXIT_CRITICAL(&streamMux);
}

static bool isStreamActive() {
    bool active;

    portENTER_CRITICAL(&streamMux);

    active = streamActive;

    portEXIT_CRITICAL(&streamMux);

    return active;
}

static void writeFrameHeader(uint8_t *h, uint32_t sequence) {
    h[0]='B'; h[1]='T'; h[2]='T'; h[3]='L';
    for (int i=0;i<4;++i) h[4+i]=(sequence>>(8*i))&0xff;
    h[8]=CAMERA_WIDTH&0xff; h[9]=CAMERA_WIDTH>>8;
    h[10]=CAMERA_HEIGHT&0xff; h[11]=CAMERA_HEIGHT>>8;
    for (int i=0;i<4;++i) h[12+i]=(CAMERA_BYTES>>(8*i))&0xff;
}
static void rawStreamTask(void *parameter) {
    httpd_req_t *req=(httpd_req_t *)parameter;
    esp_err_t result=httpd_resp_set_type(req,"application/octet-stream");
    if(result==ESP_OK) result=httpd_resp_set_hdr(req,"Access-Control-Allow-Origin","*");
    if(result==ESP_OK) result=httpd_resp_set_hdr(req,"Cache-Control","no-store");
    uint32_t sequence=0,captured=0,transmitted=0,consecutive=0;
    uint64_t captureTotal=0,transmitTotal=0;
    int64_t windowStart=esp_timer_get_time();
    Serial.println("Raw video client connected");
    while(result==ESP_OK) {
        int64_t captureStart=esp_timer_get_time();
        camera_fb_t *fb=esp_camera_fb_get();
        uint32_t captureUs=(uint32_t)(esp_timer_get_time()-captureStart);
        if(!fb) {
            captureFailures = captureFailures + 1;
            if(++consecutive==1 || consecutive%5==0)
                Serial.printf("[CAM] capture failed (%lu consecutive)\n",(unsigned long)consecutive);
            if(consecutive>=10) break;
            vTaskDelay(pdMS_TO_TICKS(20)); continue;
        }
        if(!validCameraFrame(fb)) {
            invalidFrames = invalidFrames + 1;
            Serial.printf("[CAM] invalid frame: %ux%u len=%u format=%d\n",
                          fb->width,fb->height,(unsigned)fb->len,(int)fb->format);
            esp_camera_fb_return(fb);
            if(++consecutive>=10) break;
            continue;
        }
        consecutive=0; ++captured; captureTotal+=captureUs;
        uint8_t header[16]; writeFrameHeader(header,sequence);
        int64_t transmitStart=esp_timer_get_time();
        result=httpd_resp_send_chunk(req,(const char *)header,sizeof(header));
        if(result==ESP_OK) result=httpd_resp_send_chunk(req,(const char *)fb->buf,CAMERA_BYTES);
        uint32_t transmitUs=(uint32_t)(esp_timer_get_time()-transmitStart);
        esp_camera_fb_return(fb);
        if(result!=ESP_OK) break;
        ++sequence; ++transmitted; framesSent = framesSent + 1; transmitTotal+=transmitUs;
        int64_t elapsed=esp_timer_get_time()-windowStart;
        if(elapsed>=1000000) {
            captureFpsX100=(uint32_t)((uint64_t)captured*100000000ULL/elapsed);
            transmitFpsX100=(uint32_t)((uint64_t)transmitted*100000000ULL/elapsed);
            averageCaptureUs=captured?captureTotal/captured:0;
            averageTransmitUs=transmitted?transmitTotal/transmitted:0;
            Serial.printf("[CAM] capture=%lu.%02lu FPS transmit=%lu.%02lu FPS capture=%luus send=%luus sent=%lu failures=%lu invalid=%lu\n",
                (unsigned long)(captureFpsX100/100),(unsigned long)(captureFpsX100%100),
                (unsigned long)(transmitFpsX100/100),(unsigned long)(transmitFpsX100%100),
                (unsigned long)averageCaptureUs,(unsigned long)averageTransmitUs,
                (unsigned long)framesSent,(unsigned long)captureFailures,(unsigned long)invalidFrames);
            captured=transmitted=0; captureTotal=transmitTotal=0; windowStart=esp_timer_get_time();
        }
        vTaskDelay(1);
    }
    captureFpsX100=0; transmitFpsX100=0;
    Serial.printf("Raw video client disconnected: %d\n",(int)result);
    httpd_req_async_handler_complete(req);
    releaseStream();
    vTaskDelete(nullptr);
}
static esp_err_t rawHandler(httpd_req_t *req) {
    if(!cameraReady) {
        httpd_resp_set_status(req,"503 Service Unavailable");
        httpd_resp_set_hdr(req,"Access-Control-Allow-Origin","*");
        return httpd_resp_sendstr(req,"OV7670 camera unavailable");
    }
    if(!claimStream()) {
        httpd_resp_set_status(req,"503 Service Unavailable");
        httpd_resp_set_hdr(req,"Access-Control-Allow-Origin","*");
        return httpd_resp_sendstr(req,"Video client already active");
    }
    httpd_req_t *asyncReq=nullptr;
    if(httpd_req_async_handler_begin(req,&asyncReq)!=ESP_OK) {
        releaseStream();
        httpd_resp_set_status(req,"503 Service Unavailable");
        return httpd_resp_sendstr(req,"Cannot start async stream");
    }
    if(xTaskCreatePinnedToCore(rawStreamTask,"raw_stream",8192,asyncReq,1,nullptr,0)!=pdPASS) {
        httpd_resp_set_status(asyncReq,"503 Service Unavailable");
        httpd_resp_sendstr(asyncReq,"Cannot create raw task");
        httpd_req_async_handler_complete(asyncReq);
        releaseStream();
    }
    return ESP_OK;
}
