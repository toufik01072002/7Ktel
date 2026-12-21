package org.sevenktel.radiobridge;

/** Maps Android 11 TelephonyManager SIM states to the narrow 7Ktel wire API. */
final class SimStateMapper {
    static final String UNKNOWN = "error";
    static final String ABSENT = "absent";
    static final String PIN_REQUIRED = "pin_required";
    static final String PUK_REQUIRED = "puk_required";
    static final String NOT_READY = "not_ready";
    static final String READY = "ready";
    static final String ERROR = "error";

    private SimStateMapper() {}

    static String map(int state) {
        switch (state) {
            case 1: return ABSENT;       // SIM_STATE_ABSENT
            case 2: return PIN_REQUIRED; // SIM_STATE_PIN_REQUIRED
            case 3: return PUK_REQUIRED; // SIM_STATE_PUK_REQUIRED
            case 4: return NOT_READY;    // SIM_STATE_NETWORK_LOCKED
            case 5: return READY;        // SIM_STATE_READY
            case 6: return NOT_READY;    // SIM_STATE_NOT_READY
            case 7: return ERROR;        // SIM_STATE_PERM_DISABLED
            case 8: return ERROR;        // SIM_STATE_CARD_IO_ERROR
            case 9: return ERROR;        // SIM_STATE_CARD_RESTRICTED
            case 0:
            default: return UNKNOWN;    // Never turn UNKNOWN into ABSENT.
        }
    }
}
