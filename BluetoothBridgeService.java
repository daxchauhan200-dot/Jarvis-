package com.jarvis.bridge;

import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothServerSocket;
import android.bluetooth.BluetoothSocket;
import android.content.Context;
import android.content.Intent;
import android.hardware.camera2.CameraManager;
import android.net.Uri;
import android.os.BatteryManager;
import android.util.Log;

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.util.UUID;

/**
 * Starter Android Bluetooth SPP (Serial Port Profile) Listener.
 * Connects to your PC Bluetooth Dongle running the C++ JARVIS Assistant.
 *
 * Required AndroidManifest permissions:
 *   <uses-permission android:name="android.permission.BLUETOOTH_CONNECT" />
 *   <uses-permission android:name="android.permission.BLUETOOTH_SCAN" />
 *   <uses-permission android:name="android.permission.CAMERA" />
 *   <uses-permission android:name="android.permission.CALL_PHONE" />
 */
public class BluetoothBridgeService {
    private static final String TAG = "JarvisBT";
    private static final String SERVICE_NAME = "JarvisBridge";
    private static final UUID SPP_UUID = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB");

    private final Context context;
    private boolean running = false;

    public BluetoothBridgeService(Context context) {
        this.context = context;
    }

    public void startServer() {
        running = true;
        new Thread(() -> {
            BluetoothAdapter adapter = BluetoothAdapter.getDefaultAdapter();
            if (adapter == null) return;

            while (running) {
                try (BluetoothServerSocket server =
                             adapter.listenUsingRfcommWithServiceRecord(SERVICE_NAME, SPP_UUID)) {
                    Log.i(TAG, "Waiting for PC JARVIS Bluetooth connection...");
                    BluetoothSocket socket = server.accept();
                    Log.i(TAG, "PC Connected!");
                    handleClient(socket);
                } catch (Exception e) {
                    Log.e(TAG, "BT Server error: " + e.getMessage());
                }
            }
        }).start();
    }

    private void handleClient(BluetoothSocket socket) {
        try (BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()));
             OutputStream out = socket.getOutputStream()) {

            String line;
            while ((line = in.readLine()) != null) {
                String cmd = line.trim();
                String reply = executeCommand(cmd);
                out.write((reply + "\n").getBytes());
                out.flush();
            }
        } catch (Exception e) {
            Log.e(TAG, "Connection closed: " + e.getMessage());
        }
    }

    private String executeCommand(String cmd) {
        try {
            if ("STATUS".equals(cmd)) {
                BatteryManager bm = (BatteryManager) context.getSystemService(Context.BATTERY_SERVICE);
                int level = bm.getIntProperty(BatteryManager.BATTERY_PROPERTY_CAPACITY);
                return "PHONE_OK|BATTERY=" + level + "%";
            } else if ("FLASH_ON".equals(cmd)) {
                setTorch(true);
                return "FLASH_ON_OK";
            } else if ("FLASH_OFF".equals(cmd)) {
                setTorch(false);
                return "FLASH_OFF_OK";
            } else if (cmd.startsWith("CALL:")) {
                String number = cmd.substring(5).trim();
                Intent call = new Intent(Intent.ACTION_DIAL, Uri.parse("tel:" + number));
                call.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                context.startActivity(call);
                return "DIALER_OPENED:" + number;
            }
        } catch (Exception e) {
            return "ERR:" + e.getMessage();
        }
        return "UNKNOWN_CMD:" + cmd;
    }

    private void setTorch(boolean on) throws Exception {
        CameraManager cm = (CameraManager) context.getSystemService(Context.CAMERA_SERVICE);
        String id = cm.getCameraIdList()[0];
        cm.setTorchMode(id, on);
    }

    public void stop() {
        running = false;
    }
}
