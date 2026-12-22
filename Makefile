CC ?= cc
AR ?= ar
PREFIX ?= /usr
BINDIR ?= $(PREFIX)/bin
LIBDIR ?= $(PREFIX)/lib
INCLUDEDIR ?= $(PREFIX)/include
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -D_DEFAULT_SOURCE -Iinclude
TARGET = build/7ktel
MODEMD = build/7ktel-modemd
CTL = build/7ktelctl
UI = build/7ktel-ui
SIPC5_TEST = build/test-sipc5
ROUTER_TEST = build/test-router
DISPATCH_TEST = build/test-dispatch
SIM_TEST = build/test-sim
SIM_SERVICE_TEST = build/test-sim-service
SIM_SYSFS_TEST = build/test-sim-sysfs-backend
EVENT_TEST = build/test-event
CLIENT_TEST = build/test-client
SIPC5_RX_TEST = build/test-sipc5-rx
LINK_TEST = build/test-link
SESSION_TEST = build/test-session
RX_PUMP_TEST = build/test-rx-pump
TX_PUMP_TEST = build/test-tx-pump
TRANSPORT_TEST = build/test-transport
APN_TEST = build/test-apn
APN_STORE_TEST = build/test-apn-store
DATA_STATE_TEST = build/test-data-state
NET_COLLECTOR_TEST = build/test-net-collector
DATA_CONTROLLER_TEST = build/test-data-controller
A205W_DATA_PROTOCOL_TEST = build/test-a205w-data-protocol
DATA_CONTROL_MACHINE_TEST = build/test-data-control-machine
SIM_UI_TEST = build/test-sim-ui
RADIO_RUNTIME_TEST = build/test-radio-runtime-probe
RADIO_SIPC_TEST = build/test-radio-sipc
RADIO_PIPELINE_TEST = build/test-radio-pipeline
SMS_PDU_TEST = build/test-sms-pdu
SMS_SERVICE_TEST = build/test-sms-service
OFONO_BACKEND_TEST = build/test-ofono-backend
DBUS_CFLAGS = $(shell pkg-config --cflags dbus-1)
DBUS_LIBS = $(shell pkg-config --libs dbus-1)
CLIENT_LIB = build/lib7ktel-client.a

.PHONY: all check install clean
all: $(TARGET) $(MODEMD) $(CTL) $(UI) $(CLIENT_LIB)

$(TARGET): src/7ktel.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@

$(MODEMD): src/7ktel-modemd.c src/radio_sipc.c src/radio_runtime_probe.c src/router.c src/dispatch.c src/sim.c src/sim_service.c src/sim_sysfs_backend.c src/event.c src/apn.c src/apn_store.c src/data_state.c src/net_collector.c src/data_controller.c src/data_backend.c src/ofono_backend.c include/7ktel/ofono_backend.h include/7ktel/net_collector.h include/7ktel/data_state.h include/7ktel/radio_sipc.h include/7ktel/data_controller.h include/7ktel/data_backend.h include/7ktel/event.h include/7ktel/router.h include/7ktel/dispatch.h include/7ktel/sim.h include/7ktel/sim_service.h include/7ktel/sim_sysfs_backend.h include/7ktel/apn.h include/7ktel/apn_store.h
	mkdir -p build
	$(CC) $(CFLAGS) $(DBUS_CFLAGS) src/7ktel-modemd.c src/radio_sipc.c src/radio_runtime_probe.c src/router.c src/dispatch.c src/sim.c src/sim_service.c src/sim_sysfs_backend.c src/event.c src/apn.c src/apn_store.c src/data_state.c src/net_collector.c src/data_controller.c src/data_backend.c src/ofono_backend.c -o $@ $(DBUS_LIBS)

$(CTL): src/7ktelctl.c src/client.c src/apn.c include/7ktel/client.h include/7ktel/apn.h
	mkdir -p build
	$(CC) $(CFLAGS) src/7ktelctl.c src/client.c src/apn.c -o $@

$(UI): src/7ktel-ui.c src/sim_ui.c src/client.c include/7ktel/sim_ui.h include/7ktel/client.h include/7ktel/data_state.h
	mkdir -p build
	$(CC) $(CFLAGS) $(shell pkg-config --cflags sdl2 SDL2_ttf) src/7ktel-ui.c src/sim_ui.c src/client.c src/apn.c -o $@ $(shell pkg-config --libs sdl2 SDL2_ttf)

$(CLIENT_LIB): src/client.c src/apn.c include/7ktel/client.h include/7ktel/apn.h
	mkdir -p build
	$(CC) $(CFLAGS) -c src/client.c -o build/client.o
	$(CC) $(CFLAGS) -c src/apn.c -o build/apn-client.o
	$(AR) rcs $@ build/client.o build/apn-client.o

$(CLIENT_TEST): tests/test_client.c src/client.c src/apn.c include/7ktel/client.h include/7ktel/apn.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_client.c src/client.c src/apn.c -o $@

$(SIPC5_TEST): tests/test_sipc5.c src/sipc5.c src/sipc5_encode.c include/7ktel/sipc5.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sipc5.c src/sipc5.c src/sipc5_encode.c -o $@

$(ROUTER_TEST): tests/test_router.c src/router.c include/7ktel/router.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_router.c src/router.c -o $@

$(DISPATCH_TEST): tests/test_dispatch.c src/dispatch.c src/router.c include/7ktel/dispatch.h include/7ktel/router.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_dispatch.c src/dispatch.c src/router.c -o $@

$(SIM_TEST): tests/test_sim.c src/sim.c src/event.c include/7ktel/sim.h include/7ktel/event.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sim.c src/sim.c src/event.c -o $@

$(EVENT_TEST): tests/test_event.c src/event.c include/7ktel/event.h include/7ktel/sim.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_event.c src/event.c -o $@

$(SIM_SERVICE_TEST): tests/test_sim_service.c src/sim_service.c src/sim.c src/event.c include/7ktel/sim_service.h include/7ktel/sim.h include/7ktel/event.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sim_service.c src/sim_service.c src/sim.c src/event.c -o $@

$(SIM_SYSFS_TEST): tests/test_sim_sysfs_backend.c src/sim_sysfs_backend.c include/7ktel/sim_sysfs_backend.h include/7ktel/sim.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sim_sysfs_backend.c src/sim_sysfs_backend.c -o $@

$(SIPC5_RX_TEST): tests/test_sipc5_rx.c src/sipc5_rx.c src/sipc5.c src/router.c include/7ktel/sipc5_rx.h include/7ktel/sipc5.h include/7ktel/router.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sipc5_rx.c src/sipc5_rx.c src/sipc5.c src/router.c -o $@

$(LINK_TEST): tests/test_link.c src/link.c include/7ktel/link.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_link.c src/link.c -o $@

$(SESSION_TEST): tests/test_session.c src/session.c src/link.c src/tx_pump.c src/sipc5_encode.c src/sipc5_rx.c src/sipc5.c src/router.c include/7ktel/session.h include/7ktel/tx_pump.h include/7ktel/link.h include/7ktel/tx_pump.h include/7ktel/sipc5_rx.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_session.c src/session.c src/link.c src/tx_pump.c src/sipc5_encode.c src/sipc5_rx.c src/sipc5.c src/router.c -o $@

$(RX_PUMP_TEST): tests/test_rx_pump.c src/rx_pump.c src/session.c src/tx_pump.c src/sipc5_encode.c src/link.c src/sipc5_rx.c src/sipc5.c src/router.c include/7ktel/rx_pump.h include/7ktel/session.h include/7ktel/tx_pump.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_rx_pump.c src/rx_pump.c src/session.c src/tx_pump.c src/sipc5_encode.c src/link.c src/sipc5_rx.c src/sipc5.c src/router.c -o $@

$(TX_PUMP_TEST): tests/test_tx_pump.c src/tx_pump.c include/7ktel/tx_pump.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_tx_pump.c src/tx_pump.c -o $@

$(APN_TEST): tests/test_apn.c src/apn.c include/7ktel/apn.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_apn.c src/apn.c -o $@

$(APN_STORE_TEST): tests/test_apn_store.c src/apn_store.c src/apn.c include/7ktel/apn_store.h include/7ktel/apn.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_apn_store.c src/apn_store.c src/apn.c -o $@

$(TRANSPORT_TEST): tests/test_transport.c src/transport.c src/transport_sim.c include/7ktel/transport.h include/7ktel/transport_sim.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_transport.c src/transport.c src/transport_sim.c -o $@

$(DATA_STATE_TEST): tests/test_data_state.c src/data_state.c include/7ktel/data_state.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_data_state.c src/data_state.c -o $@

$(NET_COLLECTOR_TEST): tests/test_net_collector.c src/net_collector.c src/data_state.c include/7ktel/net_collector.h include/7ktel/data_state.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_net_collector.c src/net_collector.c src/data_state.c -o $@

$(DATA_CONTROLLER_TEST): tests/test_data_controller.c src/data_controller.c src/data_backend.c include/7ktel/data_controller.h include/7ktel/data_backend.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_data_controller.c src/data_controller.c src/data_backend.c -o $@

$(A205W_DATA_PROTOCOL_TEST): tests/test_a205w_data_protocol.c src/a205w_data_protocol.c include/7ktel/a205w_data_protocol.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_a205w_data_protocol.c src/a205w_data_protocol.c -o $@

$(DATA_CONTROL_MACHINE_TEST): tests/test_data_control_machine.c src/data_control_machine.c include/7ktel/data_control_machine.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_data_control_machine.c src/data_control_machine.c -o $@

$(SIM_UI_TEST): tests/test_sim_ui.c src/sim_ui.c include/7ktel/sim_ui.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sim_ui.c src/sim_ui.c -o $@

$(RADIO_RUNTIME_TEST): tests/test_radio_runtime_probe.c src/radio_runtime_probe.c include/7ktel/radio_runtime_probe.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_radio_runtime_probe.c src/radio_runtime_probe.c -o $@

$(RADIO_SIPC_TEST): tests/test_radio_sipc.c src/radio_sipc.c include/7ktel/radio_sipc.h include/7ktel/data_state.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_radio_sipc.c src/radio_sipc.c -o $@

$(RADIO_PIPELINE_TEST): tests/test_radio_pipeline.c src/radio_sipc.c src/sipc5_rx.c src/sipc5.c src/router.c src/dispatch.c src/sipc5_encode.c include/7ktel/radio_sipc.h include/7ktel/sipc5_rx.h include/7ktel/sipc5.h include/7ktel/router.h include/7ktel/dispatch.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_radio_pipeline.c src/radio_sipc.c src/sipc5_rx.c src/sipc5.c src/router.c src/dispatch.c src/sipc5_encode.c -o $@

$(SMS_PDU_TEST): tests/test_sms_pdu.c src/sms_pdu.c include/7ktel/sms_pdu.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sms_pdu.c src/sms_pdu.c -o $@

$(OFONO_BACKEND_TEST): tests/test_ofono_backend.c src/ofono_backend.c src/sim_service.c src/sim.c src/event.c include/7ktel/ofono_backend.h include/7ktel/radio_sipc.h include/7ktel/sim_service.h
	mkdir -p build
	$(CC) $(CFLAGS) $(DBUS_CFLAGS) tests/test_ofono_backend.c src/ofono_backend.c src/sim_service.c src/sim.c src/event.c -o $@ $(DBUS_LIBS)

$(SMS_SERVICE_TEST): tests/test_sms_service.c src/sms_service.c src/sms_pdu.c include/7ktel/sms_service.h include/7ktel/sms_pdu.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sms_service.c src/sms_service.c src/sms_pdu.c -o $@

check: all $(SMS_SERVICE_TEST) $(RADIO_PIPELINE_TEST) $(NET_COLLECTOR_TEST) $(DATA_STATE_TEST) $(DATA_CONTROLLER_TEST) $(A205W_DATA_PROTOCOL_TEST) $(DATA_CONTROL_MACHINE_TEST) $(SIM_UI_TEST) $(OFONO_BACKEND_TEST) $(RADIO_RUNTIME_TEST) $(TX_PUMP_TEST) $(RX_PUMP_TEST) $(SESSION_TEST) $(LINK_TEST) $(SIPC5_RX_TEST) $(SIPC5_TEST) $(ROUTER_TEST) $(DISPATCH_TEST) $(SIM_TEST) $(SIM_SERVICE_TEST) $(SIM_SYSFS_TEST) $(EVENT_TEST) $(CLIENT_TEST) $(TRANSPORT_TEST) $(APN_TEST) $(APN_STORE_TEST) $(RADIO_SIPC_TEST) $(SMS_PDU_TEST)
	sh tests/smoke.sh ./$(TARGET)
	./$(SIPC5_TEST)
	./$(SIPC5_RX_TEST)
	./$(LINK_TEST)
	./$(SESSION_TEST)
	./$(RX_PUMP_TEST)
	./$(TX_PUMP_TEST)
	./$(ROUTER_TEST)
	./$(DISPATCH_TEST)
	./$(SIM_TEST)
	./$(SIM_SERVICE_TEST)
	./$(SIM_SYSFS_TEST)
	./$(EVENT_TEST)
	./$(CLIENT_TEST)
	./$(TRANSPORT_TEST)
	./$(APN_TEST)
	./$(APN_STORE_TEST)
	./$(DATA_STATE_TEST)
	./$(NET_COLLECTOR_TEST)
	./$(DATA_CONTROLLER_TEST)
	./$(A205W_DATA_PROTOCOL_TEST)
	./$(DATA_CONTROL_MACHINE_TEST)
	./$(SIM_UI_TEST)
	./$(RADIO_RUNTIME_TEST)
	./$(RADIO_SIPC_TEST)
	./$(SMS_PDU_TEST)
	./$(SMS_SERVICE_TEST)
	./$(OFONO_BACKEND_TEST)
	./$(RADIO_PIPELINE_TEST)
	sh tests/test_modemd.sh ./$(MODEMD)

install: all
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/7ktel
	install -Dm755 $(MODEMD) $(DESTDIR)$(BINDIR)/7ktel-modemd
	install -Dm755 $(CTL) $(DESTDIR)$(BINDIR)/7ktelctl
	install -Dm755 tools/7ktel-sim-check $(DESTDIR)$(BINDIR)/7ktel-sim-check
	install -Dm755 $(UI) $(DESTDIR)$(BINDIR)/7ktel-ui
	install -Dm755 openrc/7ktel-modemd $(DESTDIR)/etc/init.d/7ktel-modemd
	install -Dm644 $(CLIENT_LIB) $(DESTDIR)$(LIBDIR)/lib7ktel-client.a
	install -Dm644 include/7ktel/client.h $(DESTDIR)$(INCLUDEDIR)/7ktel/client.h

clean:
	rm -rf build
