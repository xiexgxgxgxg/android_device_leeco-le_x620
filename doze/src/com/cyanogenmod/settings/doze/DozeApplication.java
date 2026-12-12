// SPDX-License-Identifier: Apache-2.0
package com.cyanogenmod.settings.doze;

import android.app.Application;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.database.ContentObserver;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.os.Handler;
import android.os.PowerManager;
import android.provider.Settings.System;
import android.util.Spline;
import android.view.Display;

/** Re-anchor Android 11's adaptive brightness when the user switches back to auto. */
public final class DozeApplication extends Application implements SensorEventListener {
    private final Handler handler = new Handler();
    private SensorManager manager;
    private Spline curve;
    private boolean resetPending;
    private boolean dark;
    private float lux;
    private final Runnable reset = this::restoreCurve;
    private final Runnable darken = () -> {
        if (dark && System.getFloat(getContentResolver(), System.SCREEN_AUTO_BRIGHTNESS_ADJ,
                0f) > 0f) {
            restoreCurve();
        }
    };

    @Override public void onCreate() {
        super.onCreate();
        manager = getSystemService(SensorManager.class);
        int[] levels = getResources().getIntArray(
                com.android.internal.R.array.config_autoBrightnessLevels);
        int[] values = getResources().getIntArray(
                com.android.internal.R.array.config_autoBrightnessLcdBacklightValues);
        if (values.length != levels.length + 1 || levels.length == 0) return;
        float[] x = new float[values.length];
        float[] y = new float[values.length];
        for (int i = 0; i < values.length; ++i) {
            if (i > 0) x[i] = levels[i - 1];
            y[i] = (values[i] - 1) / 254f;
        }
        curve = Spline.createSpline(x, y);
        getContentResolver().registerContentObserver(System.getUriFor(
                System.SCREEN_BRIGHTNESS_MODE), false, new ContentObserver(handler) {
            @Override public void onChange(boolean selfChange) {
                resetPending = automatic();
                listen();
            }
        });
        IntentFilter filter = new IntentFilter(Intent.ACTION_SCREEN_ON);
        filter.addAction(Intent.ACTION_SCREEN_OFF);
        registerReceiver(new BroadcastReceiver() {
            @Override public void onReceive(Context context, Intent intent) {
                listen();
            }
        }, filter);
        listen();
    }

    private boolean automatic() {
        return System.getInt(getContentResolver(), System.SCREEN_BRIGHTNESS_MODE, 0)
                == System.SCREEN_BRIGHTNESS_MODE_AUTOMATIC;
    }

    private boolean active() {
        return automatic() && getSystemService(PowerManager.class).isInteractive()
                && getSystemService(android.hardware.display.DisplayManager.class)
                        .getDisplay(Display.DEFAULT_DISPLAY).getState() == Display.STATE_ON;
    }

    private void listen() {
        handler.removeCallbacks(reset);
        handler.removeCallbacks(darken);
        manager.unregisterListener(this);
        dark = false;
        if (automatic() && getSystemService(PowerManager.class).isInteractive()) {
            manager.registerListener(this, manager.getDefaultSensor(Sensor.TYPE_LIGHT),
                    SensorManager.SENSOR_DELAY_NORMAL);
        }
    }

    @Override public void onSensorChanged(SensorEvent event) {
        lux = event.values[0];
        if (resetPending && !handler.hasCallbacks(reset)) {
            // Wait for DisplayPowerController's first valid ambient reading.
            handler.postDelayed(reset, 600);
        }
        if (dark != (lux <= 2f)) {
            dark = !dark;
            handler.removeCallbacks(darken);
            // Ignore passing shadows. A new manual adjustment in the dark is respected.
            if (dark && !resetPending) handler.postDelayed(darken, 6000);
        }
    }

    private void restoreCurve() {
        if (!active()) return;
        resetPending = false;
        // Clearing the gamma offset alone leaves the old lux/brightness anchor in memory.
        System.putFloat(getContentResolver(), System.SCREEN_AUTO_BRIGHTNESS_ADJ, 0f);
        System.putFloat(getContentResolver(), System.SCREEN_BRIGHTNESS_FLOAT, curve.interpolate(lux));
    }

    @Override public void onAccuracyChanged(Sensor sensor, int accuracy) {}
}
