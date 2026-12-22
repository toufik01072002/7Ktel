# 7Ktel graphical interface

The SDL2/SDL2_ttf application is a fullscreen touch-oriented interface for the Galaxy A20 portrait display. The navigation exposes only the implemented pages: Home, Network, SIM and Settings. The APN editor is opened from the Network page.

Home displays the local daemon availability, the raw SIM-detect sysfs value, and the actual first available rmnet interface and carrier state. Network displays live interface counters and IP data collected from sysfs, radio registration as reported by the daemon, and the saved APN profile. The SIM page shows daemon SIM status and the unmodified physical-detect value; it does not infer SIM insertion/removal while the sysfs polarity is unverified. APN editing validates and persists the profile through the daemon API.

Call and SMS screens are deliberately not exposed in navigation because no working call-control or SMS modem transport exists yet. Data-session activation is not presented as successful: the control remains unavailable until a real backend is implemented and confirms the state.

The UI queries only the local 7ktel-modemd status API and reads rmnet interface state and byte counters from sysfs. It does not open modem IPC devices, change routes or DNS, activate a packet-data session, or write APN credentials directly. No hardware success is simulated.

Runtime dependencies are SDL2, SDL2_ttf and a DejaVu Sans TrueType font. The SDL video driver must match the target display stack. CI compilation does not prove framebuffer rendering or touchscreen input; those require validation on the SM-A205W.
