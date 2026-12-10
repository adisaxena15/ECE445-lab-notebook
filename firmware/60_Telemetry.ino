static void broadcastTelemetry() {
    String msg = "TELEMETRY,";

    for (int i = 0; i < 4; ++i) {
        msg += String(tofMm[i]);

        if (i != 3) {
            msg += ",";
        }
    }

    msg += "," + String(batteryMv);
    msg += "," + String((int)hammerL.phase);
    msg += "," + String((int)hammerR.phase);
    msg += "," + String(lastImpactMs != 0 && millis() - lastImpactMs < 500 ? 1 : 0);
    msg += "," + String(hammerL.phase == HAMMER_FAULT ? 1 : 0);
    msg += "," + String(hammerR.phase == HAMMER_FAULT ? 1 : 0);
    msg += "," + String(hammerSwitchValid ? (int)hammerSwitchL : -1);
    msg += "," + String(hammerSwitchValid ? (int)hammerSwitchR : -1);

    sendWsAll(msg);
}
