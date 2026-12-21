package org.sevenktel.radiobridge;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.net.LocalServerSocket;
import android.net.LocalSocket;
import android.net.LocalSocketAddress;
import android.os.Build;
import android.os.IBinder;
import android.telephony.TelephonyManager;

import java.io.IOException;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

public final class RadioBridgeService extends Service {
    private static final String CHANNEL_ID = "7ktel-radio-bridge";
    private static final int NOTIFICATION_ID = 7201;
    private static final String SOCKET_NAME = "7ktel-radio-sim";
    private volatile boolean stopping;
    private LocalServerSocket server;
    private Thread worker;

    @Override
    public void onCreate() {
        super.onCreate();
        startForeground(NOTIFICATION_ID, buildNotification());
        worker = new Thread(this::serve, "7ktel-radio-sim");
        worker.start();
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        return START_STICKY;
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public void onDestroy() {
        stopping = true;
        LocalServerSocket current = server;
        if (current != null) {
            try { current.close(); } catch (IOException ignored) {}
        }
        if (worker != null) worker.interrupt();
        super.onDestroy();
    }

    private Notification buildNotification() {
        NotificationManager manager =
                (NotificationManager) getSystemService(Context.NOTIFICATION_SERVICE);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            NotificationChannel channel = new NotificationChannel(
                    CHANNEL_ID, "7Ktel radio bridge", NotificationManager.IMPORTANCE_MIN);
            channel.setDescription("Read-only SIM status relay to Alpine Linux");
            manager.createNotificationChannel(channel);
        }
        Notification.Builder builder = Build.VERSION.SDK_INT >= Build.VERSION_CODES.O
                ? new Notification.Builder(this, CHANNEL_ID)
                : new Notification.Builder(this);
        return builder.setSmallIcon(android.R.drawable.stat_sys_data_bluetooth)
                .setContentTitle("7Ktel radio bridge")
                .setContentText("SIM status relay active")
                .setOngoing(true)
                .build();
    }

    private void serve() {
        while (!stopping) {
            try (LocalServerSocket listener = new LocalServerSocket(
                    new LocalSocketAddress(SOCKET_NAME, LocalSocketAddress.Namespace.ABSTRACT))) {
                server = listener;
                while (!stopping) {
                    try (LocalSocket client = listener.accept()) {
                        writeStatus(client);
                    } catch (IOException e) {
                        if (!stopping) android.util.Log.w("7KtelRadioBridge",
                                "SIM bridge client disconnected");
                    }
                }
            } catch (IOException e) {
                if (!stopping) {
                    android.util.Log.e("7KtelRadioBridge",
                            "Cannot create abstract SIM socket", e);
                    try { Thread.sleep(1000); }
                    catch (InterruptedException ignored) { Thread.currentThread().interrupt(); }
                }
            } finally {
                server = null;
            }
        }
    }

    private void writeStatus(LocalSocket client) throws IOException {
        String state = readSimState();
        byte[] response = ("7KTEL-SIM/1 " + state + "\n")
                .getBytes(StandardCharsets.US_ASCII);
        OutputStream output = client.getOutputStream();
        output.write(response);
        output.flush();
    }

    private String readSimState() {
        try {
            TelephonyManager telephony =
                    (TelephonyManager) getSystemService(Context.TELEPHONY_SERVICE);
            if (telephony == null) return SimStateMapper.ERROR;
            return SimStateMapper.map(telephony.getSimState(0));
        } catch (RuntimeException e) {
            android.util.Log.w("7KtelRadioBridge", "SIM status query failed");
            return SimStateMapper.ERROR;
        }
    }
}
