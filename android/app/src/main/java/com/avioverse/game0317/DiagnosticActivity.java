package com.avioverse.game0317;

import android.app.Activity;
import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.io.ByteArrayOutputStream;
import java.io.FileInputStream;

public class DiagnosticActivity extends Activity {
    private String readFile(String name) {
        try {
            File f = new File(getFilesDir(), name);
            if (!f.exists()) return "Нет сохранённой записи.";
            FileInputStream in = new FileInputStream(f);
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buffer = new byte[1024];
            int count;
            while ((count = in.read(buffer)) != -1) out.write(buffer, 0, count);
            in.close();
            return new String(out.toByteArray(), StandardCharsets.UTF_8);
        } catch (Exception e) { return "Не удалось прочитать журнал: " + e; }
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().getDecorView().setSystemUiVisibility(0);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(24, 28, 24, 24);
        root.setBackgroundColor(0xFF080A0D);

        TextView title = new TextView(this);
        title.setText("0317  /  DIAGNOSTICS");
        title.setTextColor(0xFFFFFFFF);
        title.setTextSize(23);
        title.setGravity(Gravity.CENTER_VERTICAL);
        root.addView(title);

        TextView info = new TextView(this);
        info.setText("Версия: 0.2.0-debug\\nAndroid: " + Build.VERSION.RELEASE +
            " (API " + Build.VERSION.SDK_INT + ")" +
            "\\nМинимум: Android 7.0 (API 24)" +
            "\\nABI устройства: " + Build.SUPPORTED_ABIS[0] +
            "\\nСборка: API 35 / NDK 27.2" +
            "\\nAPK содержит: arm64-v8a + armeabi-v7a");
        info.setTextColor(0xFFB8C0CC);
        info.setTextSize(14);
        info.setPadding(0, 14, 0, 18);
        root.addView(info);

        TextView crashTitle = new TextView(this);
        crashTitle.setText("ПОСЛЕДНИЙ СБОЙ");
        crashTitle.setTextColor(0xFFFFB45C);
        crashTitle.setTextSize(15);
        root.addView(crashTitle);

        TextView report = new TextView(this);
        report.setText("Причина / сигнал:\\n" + readFile("0317_crash.txt") +
            "\\n\\nПоследний этап запуска:\\n" + readFile("0317_stage.txt"));
        report.setTextColor(0xFFE7EAF0);
        report.setTextSize(13);
        report.setPadding(0, 10, 0, 18);
        ScrollView scroll = new ScrollView(this);
        scroll.addView(report);
        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));

        Button launch = new Button(this);
        launch.setText("ЗАПУСТИТЬ ИГРУ");
        launch.setOnClickListener(v -> {
            try {
                startActivity(new Intent(this, Class.forName("android.app.NativeActivity")));
            } catch (Exception e) {
                report.setText("Не удалось запустить NativeActivity: " + e);
            }
        });
        root.addView(launch, new LinearLayout.LayoutParams(-1, -2));

        Button refresh = new Button(this);
        refresh.setText("ОБНОВИТЬ ЖУРНАЛ");
        refresh.setOnClickListener(v -> report.setText("Причина / сигнал:\\n" +
            readFile("0317_crash.txt") + "\\n\\nПоследний этап запуска:\\n" +
            readFile("0317_stage.txt")));
        root.addView(refresh, new LinearLayout.LayoutParams(-1, -2));
        setContentView(root);
    }
}