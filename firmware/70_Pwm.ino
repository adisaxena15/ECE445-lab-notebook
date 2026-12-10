static bool attachMotorPwm() {
    bool ok = true;

    ok &= ledcAttachChannel(
        PIN_DRIVE_L_PWM,
        PWM_FREQ_HZ,
        PWM_RES_BITS,
        PWM_CH_DRIVE_L
    );

    ok &= ledcAttachChannel(
        PIN_DRIVE_R_PWM,
        PWM_FREQ_HZ,
        PWM_RES_BITS,
        PWM_CH_DRIVE_R
    );

    ok &= ledcAttachChannel(
        PIN_HAMMER_L_IN1,
        PWM_FREQ_HZ,
        PWM_RES_BITS,
        PWM_CH_HAMMER_L1
    );

    ok &= ledcAttachChannel(
        PIN_HAMMER_L_IN2,
        PWM_FREQ_HZ,
        PWM_RES_BITS,
        PWM_CH_HAMMER_L2
    );

    ok &= ledcAttachChannel(
        PIN_HAMMER_R_IN1,
        PWM_FREQ_HZ,
        PWM_RES_BITS,
        PWM_CH_HAMMER_R1
    );

    ok &= ledcAttachChannel(
        PIN_HAMMER_R_IN2,
        PWM_FREQ_HZ,
        PWM_RES_BITS,
        PWM_CH_HAMMER_R2
    );

    pwmReady = ok;

    if (!pwmReady) {
        serialLine("ERROR: motor PWM initialization failed");
        digitalWrite(PIN_MOTOR_CUTOFF_EN, LOW);
        return false;
    }

    setPwmPin(PIN_DRIVE_L_PWM, 0);
    setPwmPin(PIN_DRIVE_R_PWM, 0);

    stopAllHammerOutputs();

    serialLine("Motor PWM initialized on LEDC channels 2-7");

    return true;
}
