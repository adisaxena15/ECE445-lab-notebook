static esp_timer_handle_t safetyTimer = nullptr;

static void safetyMonitorCallback(void *arg) {
    (void)arg;

    if (!systemArmed) return;

    uint32_t now = millis();
    uint8_t code = 0;

    int32_t loopAge = (int32_t)(now - loopHeartbeatMs);
    int32_t packetAge = (int32_t)(now - lastValidControlMs);

    if (loopAge > SAFETY_LOOP_TIMEOUT_MS || packetAge > SAFETY_PACKET_TIMEOUT_MS) {
        code = loopAge > 100 ? 2 : 1;
    }

    if (code == 0) return;

    digitalWrite(PIN_MOTOR_CUTOFF_EN, LOW);

    if (!safetyTripped) {
        safetyTripCode = code;
        safetyTripCount = safetyTripCount + 1;
        safetyTripped = true;
    }
}

static void startSafetyMonitor() {
    esp_timer_create_args_t args = {};
    args.callback = safetyMonitorCallback;
    args.arg = nullptr;
    args.dispatch_method = ESP_TIMER_TASK;
    args.name = "bttl_safety";
    args.skip_unhandled_events = true;

    if (esp_timer_create(&args, &safetyTimer) != ESP_OK ||
        esp_timer_start_periodic(safetyTimer, SAFETY_PERIOD_US) != ESP_OK) {
        serialLine("ERROR: safety monitor timer failed to start");
        return;
    }

    serialLine("Safety monitor running (10 ms, 300 ms packet/loop limit)");
}

static void handleSafetyTrip() {
    if (!safetyTripped) return;

    uint8_t code = safetyTripCode;
    safetyTripped = false;

    if (systemArmed) {
        disarmSystem(code == 2 ? "LOOP_STALL" : "FAILSAFE");
    }
}

static void configureTaskWatchdog() {
    esp_task_wdt_config_t cfg = {};
    cfg.timeout_ms = TASK_WDT_TIMEOUT_MS;
    cfg.idle_core_mask = (1 << 0);
    cfg.trigger_panic = true;

    if (esp_task_wdt_reconfigure(&cfg) != ESP_OK) {
        serialLine("WARNING: task watchdog reconfigure failed; using default 5 s");
    }

    enableLoopWDT();

    serialLine("Task watchdog: " + String(TASK_WDT_TIMEOUT_MS) + " ms on loop()");
}

static void debugHang(const char *source) {
    serialLine(String("DEBUG_HANG from ") + source + ": loop() stops now");
    for (;;) {
    }
}

static void updateStatusLed(uint32_t now) {
    if (!STATUS_LED_ENABLED) return;

    bool on;

    if (systemArmed) {
        on = (now / 100) % 2 == 0;
    } else if (controllerClient != NO_WS_CLIENT) {
        on = true;
    } else {
        on = (now / 500) % 2 == 0;
    }

    digitalWrite(PIN_STATUS_LED, on ? HIGH : LOW);
}

static void handleSerialCommands() {
    static char buf[16];
    static uint8_t len = 0;

    while (Serial.available() > 0) {
        char c = (char)Serial.read();

        if (c != '\n' && c != '\r') {
            if (len < sizeof(buf) - 1) buf[len++] = c;
            continue;
        }

        if (len == 0) continue;

        buf[len] = '\0';
        len = 0;

        String cmd(buf);
        cmd.trim();
        cmd.toLowerCase();

        if (cmd == "hang") {
            debugHang("serial");
        } else if (cmd == "scan") {
            if (systemArmed) {
                serialLine("scan refused: disarm first");
            } else {
                printI2cScan();
            }
        } else if (cmd == "stop") {
            disarmSystem("SERIAL_STOP");
        } else {
            serialLine("commands: hang, scan, stop");
        }
    }
}
