# 7Ktel graphical interface

The first graphical application milestone is `7ktel-ui`, a fullscreen touch-oriented SDL2/SDL2_ttf interface sized for the Galaxy A20 portrait display. It provides Home, Mobile Data, SIM and Settings pages. Touch, mouse and keyboard navigation are supported.

The UI queries only the local 7ktel-modemd status API and reads rmnet interface state and byte counters from sysfs. It does not open modem IPC devices, change routes or DNS, activate a packet-data session, or write APN credentials. It clearly marks SIM, network registration and LTE state as unverified while the real modem backend is absent. No hardware success is simulated.

Runtime dependencies are SDL2, SDL2_ttf and a DejaVu Sans TrueType font. The SDL video driver must match the target display stack. CI compilation does not prove framebuffer rendering or touchscreen input; those require validation on the SM-A205W.
