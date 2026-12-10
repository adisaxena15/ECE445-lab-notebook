#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>

#include <WebSocketsServer.h>
#include <lwip/sockets.h>
#include <VL53L1X.h>

#include "esp_camera.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_task_wdt.h"
#include "esp_system.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static void disarmSystem(const String &reason, bool broadcastEvent = true);
static void playStatusTone(uint32_t frequencyHz, uint32_t durationMs);

static void sendEvent(const String &eventName);
static void sendState();
static void updateMotorDutyLimit();
static bool readMcpInputs(uint8_t &portA, uint8_t &portB);
static void stopAllHammerOutputs();
static void startSafetyMonitor();
static void configureTaskWatchdog();
static void handleSafetyTrip();
static void updateStatusLed(uint32_t now);
static void handleSerialCommands();
static void debugHang(const char *source);

static const char *AP_SSID = "BTTL_Bot";
static const char *AP_PASSWORD = "BTTLbot445";

static const IPAddress AP_IP(192, 168, 4, 1);
static const IPAddress AP_GATEWAY(192, 168, 4, 1);
static const IPAddress AP_SUBNET(255, 255, 255, 0);

class WsServer : public WebSocketsServer
{
public:
    WsServer(uint16_t port) : WebSocketsServer(port) {}

    bool canSend(uint8_t num)
    {
        if (num >= WEBSOCKETS_SERVER_CLIENT_MAX) return false;
        WEBSOCKETS_NETWORK_CLASS *t = _clients[num].tcp;
        if (!t || !t->connected()) return false;
        int fd = t->fd();
        if (fd < 0) return false;
        fd_set ws;
        FD_ZERO(&ws);
        FD_SET(fd, &ws);
        struct timeval tv = {0, 0};
        return select(fd + 1, NULL, &ws, NULL, &tv) > 0;
    }

    void dropClient(uint8_t num)
    {
        if (num >= WEBSOCKETS_SERVER_CLIENT_MAX) return;
        if (canSend(num))
        {
            disconnect(num);
            return;
        }
        WEBSOCKETS_NETWORK_CLASS *t = _clients[num].tcp;
        if (t) t->stop();
    }
};

static WsServer webSocket(81);
static httpd_handle_t cameraHttpd = nullptr;

static bool webSocketStarted = false;

static constexpr uint8_t NO_WS_CLIENT = 255;
static uint8_t controllerClient = NO_WS_CLIENT;

static constexpr int PIN_DRIVE_L_PWM = 1;
static constexpr int PIN_DRIVE_R_PWM = 2;

static constexpr int PIN_IMPACT_SENSE = 4;
static constexpr int PIN_VBAT_SENSE = 5;

static constexpr int PIN_CAM_VSYNC = 6;
static constexpr int PIN_CAM_HREF = 7;

static constexpr int PIN_I2C_SDA = 8;
static constexpr int PIN_I2C_SCL = 9;

static constexpr int PIN_CAM_D0 = 11;
static constexpr int PIN_CAM_D1 = 10;
static constexpr int PIN_CAM_D2 = 12;
static constexpr int PIN_CAM_D3 = 18;
static constexpr int PIN_CAM_D4 = 17;
static constexpr int PIN_CAM_D5 = 16;
static constexpr int PIN_CAM_D6 = 14;
static constexpr int PIN_CAM_D7 = 48;

static constexpr int PIN_CAM_PCLK = 13;
static constexpr int PIN_CAM_XCLK = 15;

static constexpr int PIN_HAMMER_L_IN1 = 38;
static constexpr int PIN_HAMMER_L_IN2 = 39;
static constexpr int PIN_HAMMER_R_IN1 = 40;
static constexpr int PIN_HAMMER_R_IN2 = 41;

static constexpr int PIN_AUDIO_PWM = 42;

static constexpr int PIN_MOTOR_CUTOFF_EN = 47;

static constexpr int PIN_STATUS_LED = 44;
#if ARDUINO_USB_CDC_ON_BOOT
static constexpr bool STATUS_LED_ENABLED = true;
#else
#warning "Tools > USB CDC On Boot is Disabled: Serial is on GPIO43/44, so the GPIO44 WiFi LED is off. Set it to Enabled."
static constexpr bool STATUS_LED_ENABLED = false;
#endif

static constexpr uint32_t PWM_FREQ_HZ = 20000;
static constexpr uint8_t PWM_RES_BITS = 10;
static constexpr uint16_t PWM_MAX = 1023;

static constexpr uint8_t PWM_CH_DRIVE_L = 2;
static constexpr uint8_t PWM_CH_DRIVE_R = 3;

static constexpr uint8_t PWM_CH_HAMMER_L1 = 4;
static constexpr uint8_t PWM_CH_HAMMER_L2 = 5;

static constexpr uint8_t PWM_CH_HAMMER_R1 = 6;
static constexpr uint8_t PWM_CH_HAMMER_R2 = 7;

static bool pwmReady = false;

static constexpr int FALLBACK_MOTOR_PERCENT = 71;
static int motorDutyLimitPercent = FALLBACK_MOTOR_PERCENT;

static constexpr uint8_t MCP_ADDR = 0x20;

static constexpr uint8_t MCP_IODIRA = 0x00;
static constexpr uint8_t MCP_IODIRB = 0x01;

static constexpr uint8_t MCP_GPPUA = 0x0C;
static constexpr uint8_t MCP_GPPUB = 0x0D;

static constexpr uint8_t MCP_GPIOA = 0x12;
static constexpr uint8_t MCP_GPIOB = 0x13;

static constexpr uint8_t MCP_OLATA = 0x14;
static constexpr uint8_t MCP_OLATB = 0x15;

static constexpr uint8_t MCP_IOCON = 0x0A;

static constexpr uint8_t MCP_DRIVE_STBY = (1u << 0);

static constexpr uint8_t MCP_DRIVE_L_IN1 = (1u << 1);
static constexpr uint8_t MCP_DRIVE_L_IN2 = (1u << 2);

static constexpr uint8_t MCP_DRIVE_R_IN1 = (1u << 3);
static constexpr uint8_t MCP_DRIVE_R_IN2 = (1u << 4);

static constexpr uint8_t MCP_HAMMER_R_HOME = (1u << 5);
static constexpr uint8_t MCP_HAMMER_R_STRIKE = (1u << 6);

static constexpr uint8_t MCP_AUDIO_EN = (1u << 7);

static constexpr uint8_t MCP_TOF_FRONT = (1u << 0);
static constexpr uint8_t MCP_TOF_LEFT = (1u << 1);
static constexpr uint8_t MCP_TOF_RIGHT = (1u << 2);
static constexpr uint8_t MCP_TOF_REAR = (1u << 3);

static constexpr uint8_t MCP_HAMMER_L_STRIKE = (1u << 4);

static constexpr uint8_t MCP_CAM_PWDN = (1u << 5);

static constexpr uint8_t MCP_HAMMER_L_HOME = (1u << 6);

static constexpr uint8_t MCP_CAM_RESET_N = (1u << 7);

static constexpr uint8_t MCP_A_INPUT_MASK =
    MCP_HAMMER_R_HOME | MCP_HAMMER_R_STRIKE;

static constexpr uint8_t MCP_B_INPUT_MASK =
    MCP_HAMMER_L_STRIKE | MCP_HAMMER_L_HOME;

static constexpr uint8_t MCP_TOF_MASK = 0x0F;

static bool mcpReady = false;

static uint8_t mcpDirA = 0x60;
static uint8_t mcpDirB = 0x50;

static uint8_t mcpOutA = 0x00;
static uint8_t mcpOutB = MCP_CAM_RESET_N;

static constexpr uint32_t CONTROL_TIMEOUT_MS = 300;
static constexpr uint32_t STATE_BROADCAST_MS = 100;
static constexpr uint32_t MCP_POLL_MS = 10;
static constexpr uint32_t MCP_POLL_MOVING_MS = 2;
static constexpr uint32_t TOF_TELEMETRY_MS = 50;
static constexpr uint32_t TOF_POLL_MS = 10;
static constexpr uint32_t TOF_STALE_MS = 250;

static constexpr uint32_t SAFETY_PERIOD_US = 10000;
static constexpr int32_t SAFETY_PACKET_TIMEOUT_MS = 300;
static constexpr int32_t SAFETY_LOOP_TIMEOUT_MS = 300;
static constexpr uint32_t TASK_WDT_TIMEOUT_MS = 1500;

static constexpr uint32_t CONTROLLER_FRESH_MS = 1000;

static volatile bool systemArmed = false;
static bool cameraReady = false;

static volatile uint32_t lastValidControlMs = 0;
static volatile uint32_t loopHeartbeatMs = 0;
static volatile bool safetyTripped = false;
static volatile uint8_t safetyTripCode = 0;
static volatile uint32_t safetyTripCount = 0;
static uint32_t lastControllerMsgMs = 0;
static uint8_t pendingKickClient = 255;
static uint32_t mcpIoFailures = 0;
static uint32_t mcpConsecutiveFailures = 0;
static constexpr uint32_t MCP_FAIL_DISARM_COUNT = 5;
static uint32_t lastStateBroadcastMs = 0;
static uint32_t lastMcpPollMs = 0;
static uint32_t lastTofBroadcastMs = 0;

static uint16_t lastDriveSequence = 0;
static bool haveDriveSequence = false;

static int driveLeftActual = 0;
static int driveRightActual = 0;

static uint32_t batteryMv = 0;
static uint32_t batteryPinMv = 0;
static uint32_t restingBatteryMv = 0;
static uint32_t batterySampleMs = 0;
static uint32_t lastRestingBatteryMs = 0;
static uint32_t batteryWarningMs = 0;
static uint32_t lowBatterySinceMs = 0;
static bool batteryWarningSent = false;
static constexpr uint32_t BATTERY_WARN_MV = 7600;
static constexpr uint32_t HAMMER_CUTOFF_MV = 7400;
static constexpr uint32_t MOTOR_CUTOFF_MV = 6800;

static constexpr uint32_t VBAT_DIVIDER_NUM = 150;
static constexpr uint32_t VBAT_DIVIDER_DEN = 50;
static constexpr uint32_t VBAT_CAL_PERMILLE = 1000;

static constexpr bool INVERT_LEFT_DRIVE = false;
static constexpr bool INVERT_RIGHT_DRIVE = false;
static constexpr bool INVERT_HAMMER_L = true;
static constexpr bool INVERT_HAMMER_R = true;

static constexpr int CAMERA_XCLK_HZ = 10000000;
static constexpr int CAMERA_FB_COUNT = 2;
static constexpr int CAMERA_WIDTH = 320;
static constexpr int CAMERA_HEIGHT = 240;
static constexpr uint32_t CAMERA_BYTES = CAMERA_WIDTH * CAMERA_HEIGHT;
static volatile uint32_t framesSent = 0, captureFailures = 0, invalidFrames = 0;
static volatile uint32_t captureFpsX100 = 0, transmitFpsX100 = 0;
static volatile uint32_t averageCaptureUs = 0, averageTransmitUs = 0;
static bool streamActive = false;
static portMUX_TYPE streamMux = portMUX_INITIALIZER_UNLOCKED;

static VL53L1X tof[4];

static const uint8_t tofAddresses[4] = {
    0x30, 0x31, 0x32, 0x33
};

static const uint8_t tofXshutBits[4] = {
    MCP_TOF_FRONT,
    MCP_TOF_LEFT,
    MCP_TOF_RIGHT,
    MCP_TOF_REAR
};

static bool tofReady[4] = {
    false, false, false, false
};

static int tofMm[4] = {
    -1, -1, -1, -1
};

static uint32_t tofLastUpdateMs[4] = { 0, 0, 0, 0 };
static uint32_t tofUpdateCount[4] = { 0, 0, 0, 0 };
static uint32_t lastTofPollMs = 0;

enum HammerPhase : uint8_t {
    HAMMER_IDLE = 0,
    HAMMER_OUTBOUND,
    HAMMER_BRAKE_AT_STRIKE,
    HAMMER_RETURNING,
    HAMMER_BRAKE_AT_HOME,
    HAMMER_COOLDOWN,
    HAMMER_FAULT
};

struct HammerController {
    HammerPhase phase = HAMMER_IDLE;
    uint32_t phaseStartedMs = 0;
    uint32_t cooldownUntilMs = 0;
};

static HammerController hammerL;
static HammerController hammerR;

static uint8_t hammerSwitchL = 0;
static uint8_t hammerSwitchR = 0;
static bool hammerSwitchValid = false;

static uint8_t hammerUiState(const HammerController &h) {
    if (h.phase == HAMMER_COOLDOWN) return 2;

    if (
        h.phase == HAMMER_OUTBOUND ||
        h.phase == HAMMER_BRAKE_AT_STRIKE ||
        h.phase == HAMMER_RETURNING ||
        h.phase == HAMMER_BRAKE_AT_HOME
    ) {
        return 1;
    }

    return 0;
}

static void serialLine(const String &s) {
    Serial.println(s);
}

static bool mcpWriteReg(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(MCP_ADDR);
    Wire.write(reg);
    Wire.write(value);

    return Wire.endTransmission() == 0;
}

static bool mcpReadReg(uint8_t reg, uint8_t &value) {
    Wire.beginTransmission(MCP_ADDR);
    Wire.write(reg);

    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    if (Wire.requestFrom((int)MCP_ADDR, 1) != 1) {
        return false;
    }

    value = Wire.read();

    return true;
}

static bool mcpWritePortA() {
    return mcpWriteReg(MCP_OLATA, mcpOutA);
}

static bool mcpWritePortB() {
    return mcpWriteReg(MCP_OLATB, mcpOutB);
}

static uint16_t percentToDuty(int percent) {
    percent = constrain(percent, 0, motorDutyLimitPercent);

    return (uint32_t)percent * PWM_MAX / 100u;
}

static int applyMotorLimit(int command) {
    command = constrain(command, -100, 100);

    return (command * motorDutyLimitPercent) / 100;
}

static void setPwmPin(int pin, uint16_t duty) {
    if (!pwmReady) return;
    ledcWrite(pin, duty);
}

static bool parseLongStrict(const String &value, long &result) {
    if (value.length() == 0) return false;

    char *end = nullptr;

    result = strtol(value.c_str(), &end, 10);

    return end != value.c_str() && *end == '\0';
}
