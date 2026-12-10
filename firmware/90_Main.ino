static void onWifiEvent(arduino_event_id_t ev, arduino_event_info_t info)
{
    if (ev == ARDUINO_EVENT_WIFI_AP_STACONNECTED)
    {
        Serial.printf("[%lu] WIFI: client joined (aid %d)\n",
            millis(), info.wifi_ap_staconnected.aid);
    }
    else if (ev == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED)
    {
        Serial.printf("[%lu] WIFI: client left (aid %d, reason %d)\n",
            millis(), info.wifi_ap_stadisconnected.aid,
            info.wifi_ap_stadisconnected.reason);
    }
}

void setup() {

    pinMode(PIN_MOTOR_CUTOFF_EN, OUTPUT);

    digitalWrite(PIN_MOTOR_CUTOFF_EN, LOW);

    const int motorPins[] = {
        PIN_DRIVE_L_PWM,
        PIN_DRIVE_R_PWM,
        PIN_HAMMER_L_IN1,
        PIN_HAMMER_L_IN2,
        PIN_HAMMER_R_IN1,
        PIN_HAMMER_R_IN2,
        PIN_AUDIO_PWM
    };

    for (int pin : motorPins) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }

    pinMode(PIN_IMPACT_SENSE, INPUT);
    pinMode(PIN_VBAT_SENSE, INPUT);
    analogSetPinAttenuation(PIN_VBAT_SENSE, ADC_11db);

    if (STATUS_LED_ENABLED) {
        pinMode(PIN_STATUS_LED, OUTPUT);
        digitalWrite(PIN_STATUS_LED, LOW);
    }

    Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
    Serial.setTxTimeoutMs(0);
#endif

    delay(1200);

    serialLine("");
    serialLine("========================================");
    serialLine("BTTL BOT / ESP32-S3 CONTROLLER");
    serialLine("MOTOR CUTOFF LOW");
    serialLine("SYSTEM DISARMED");
    serialLine("========================================");

    Wire.begin(
        PIN_I2C_SDA,
        PIN_I2C_SCL,
        400000
    );

    Wire.setClock(400000);

    Wire.setTimeOut(20);

    delay(50);

    printI2cScan();

    bool mcpOk = initMcp23017();

    if (!mcpOk) {
        serialLine(
            "WARNING: MCP unavailable; motor ARM will be disabled"
        );
    }

    cameraReady = initCamera();

    if (!cameraReady) {
        serialLine(
            "WARNING: camera unavailable; control will continue"
        );
    }

    if (mcpOk) {
        initTofSensors();

        serialLine("I2C scan after ToF initialization:");

        printI2cScan();
    }

    attachMotorPwm();

    initImpactAudio();

    digitalWrite(PIN_MOTOR_CUTOFF_EN, LOW);

    WiFi.onEvent(onWifiEvent);

    WiFi.mode(WIFI_AP);

    WiFi.setSleep(false);

    WiFi.softAPConfig(
        AP_IP,
        AP_GATEWAY,
        AP_SUBNET
    );

    bool apOk = WiFi.softAP(
        AP_SSID,
        AP_PASSWORD,
        6,
        false,
        2
    );

    if (apOk) {
        serialLine("Wi-Fi AP started");

        serialLine(
            "SSID: " + String(AP_SSID)
        );

        serialLine(
            "IP: " + WiFi.softAPIP().toString()
        );

    } else {
        serialLine("ERROR: Wi-Fi AP failed");
    }

    startHttpServer();

    webSocket.begin();

    webSocket.onEvent(webSocketEvent);

    webSocketStarted = true;

    lastValidControlMs = millis();

    lastStateBroadcastMs = millis();

    lastTofBroadcastMs = millis();
    batterySampleMs = millis() - BATTERY_SAMPLE_MS;
    updateBattery(millis());

    loopHeartbeatMs = millis();
    startSafetyMonitor();

    serialLine("");
    serialLine("========================================");
    serialLine("BTTL BOT READY");
    serialLine("========================================");

    serialLine(
        "Camera: " +
        String(cameraReady ? "READY" : "FAILED")
    );

    serialLine(
        "MCP23017: " +
        String(mcpReady ? "READY" : "FAILED")
    );

    serialLine(
        "PWM: " +
        String(pwmReady ? "READY" : "FAILED")
    );

    serialLine(
        "Wi-Fi: http://192.168.4.1"
    );

    serialLine(
        "Camera viewer: http://192.168.4.1/stream"
    );

    serialLine(
        "Status: http://192.168.4.1/status"
    );

    serialLine(
        "WebSocket: ws://192.168.4.1:81/"
    );

    serialLine("Motors remain DISARMED until ARM.");

    serialLine("Serial commands: hang, scan, stop");

    vTaskPrioritySet(nullptr, 4);
    configureTaskWatchdog();

}

void loop() {

    loopHeartbeatMs = millis();

    webSocket.loop();

    if (pendingKickClient != NO_WS_CLIENT) {
        uint8_t kick = pendingKickClient;
        pendingKickClient = NO_WS_CLIENT;
        webSocket.dropClient(kick);
    }

    handleSafetyTrip();

    handleSerialCommands();

    uint32_t now = millis();

    updateBattery(now);

    if (
        systemArmed &&
        now - lastValidControlMs > CONTROL_TIMEOUT_MS
    ) {
        disarmSystem("FAILSAFE");
    }

    updateHammers(now);

    updateImpactAudio(now);

    pollTofSensors(now);

    if (
        now - lastStateBroadcastMs >= STATE_BROADCAST_MS
    ) {
        lastStateBroadcastMs = now;

        sendState();
    }

    if (
        now - lastTofBroadcastMs >= TOF_TELEMETRY_MS
    ) {
        lastTofBroadcastMs = now;

        broadcastTelemetry();
    }

    updateStatusLed(now);

    delay(1);
}
