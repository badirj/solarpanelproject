package com.badir.solarmonitor;

import android.os.Bundle;

import androidx.appcompat.app.AppCompatActivity;


import android.widget.TextView;
import android.widget.Toast;


import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;


import android.widget.Button;


import com.google.firebase.database.DataSnapshot;
import com.google.firebase.database.DatabaseError;
import com.google.firebase.database.DatabaseReference;
import com.google.firebase.database.FirebaseDatabase;
import com.google.firebase.database.ValueEventListener;



public class MainActivity extends AppCompatActivity {

    private TextView solarVoltageText, batteryVoltageText, chargeCurrentText,
            batteryPercentageText, systemStatusText, lastUpdateText;
    private Button refreshButton;
    private DatabaseReference databaseRef;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        // Firebase Database referansı
        FirebaseDatabase database = FirebaseDatabase.getInstance();
        databaseRef = database.getReference();

        // UI elementlerini bul
        initializeViews();

        // Refresh butonuna tıklanma olayı
        refreshButton.setOnClickListener(v -> loadSolarData());

        // İlk veri yüklemesi
        loadSolarData();

        // Otomatik güncelleme için listener
        setupRealtimeListener();
    }

    private void initializeViews() {
        solarVoltageText = findViewById(R.id.solarVoltageText);
        batteryVoltageText = findViewById(R.id.batteryVoltageText);
        chargeCurrentText = findViewById(R.id.chargeCurrentText);
        batteryPercentageText = findViewById(R.id.batteryPercentageText);
        systemStatusText = findViewById(R.id.systemStatusText);
        lastUpdateText = findViewById(R.id.lastUpdateText);
        refreshButton = findViewById(R.id.refreshButton);
    }

    private void loadSolarData() {
        // Current data oku
        databaseRef.child("solar_data").child("current").addListenerForSingleValueEvent(new ValueEventListener() {
            @Override
            public void onDataChange(DataSnapshot dataSnapshot) {
                if (dataSnapshot.exists()) {
                    try {
                        // Verileri oku
                        Double solarVoltage = dataSnapshot.child("solar_voltage").getValue(Double.class);
                        Double batteryVoltage = dataSnapshot.child("battery_voltage").getValue(Double.class);
                        Double chargeCurrent = dataSnapshot.child("charge_current").getValue(Double.class);
                        Long chargePercentage = dataSnapshot.child("charge_percentage").getValue(Long.class);
                        String systemStatus = dataSnapshot.child("system_status").getValue(String.class);
                        String timestamp = dataSnapshot.child("timestamp").getValue(String.class);

                        // UI'ı güncelle
                        updateUI(solarVoltage, batteryVoltage, chargeCurrent, chargePercentage, systemStatus, timestamp);

                        Toast.makeText(MainActivity.this, "Veriler güncellendi", Toast.LENGTH_SHORT).show();

                    } catch (Exception e) {
                        Toast.makeText(MainActivity.this, "Veri okuma hatası: " + e.getMessage(), Toast.LENGTH_SHORT).show();
                    }
                } else {
                    Toast.makeText(MainActivity.this, "Veri bulunamadı", Toast.LENGTH_SHORT).show();
                }
            }

            @Override
            public void onCancelled(DatabaseError databaseError) {
                Toast.makeText(MainActivity.this, "Bağlantı hatası: " + databaseError.getMessage(), Toast.LENGTH_LONG).show();
            }
        });
    }

    private void setupRealtimeListener() {
        databaseRef.child("solar_data").child("current").addValueEventListener(new ValueEventListener() {
            @Override
            public void onDataChange(DataSnapshot dataSnapshot) {
                if (dataSnapshot.exists()) {
                    try {
                        Double solarVoltage = dataSnapshot.child("solar_voltage").getValue(Double.class);
                        Double batteryVoltage = dataSnapshot.child("battery_voltage").getValue(Double.class);
                        Double chargeCurrent = dataSnapshot.child("charge_current").getValue(Double.class);
                        Long chargePercentage = dataSnapshot.child("charge_percentage").getValue(Long.class);
                        String systemStatus = dataSnapshot.child("system_status").getValue(String.class);
                        String timestamp = dataSnapshot.child("timestamp").getValue(String.class);

                        updateUI(solarVoltage, batteryVoltage, chargeCurrent, chargePercentage, systemStatus, timestamp);

                    } catch (Exception e) {
                        // Hata durumunda logla ama toast gösterme (çok fazla olabilir)
                    }
                }
            }

            @Override
            public void onCancelled(DatabaseError databaseError) {
                // Bağlantı hatası
            }
        });
    }

    private void updateUI(Double solarVoltage, Double batteryVoltage, Double chargeCurrent,
                          Long chargePercentage, String systemStatus, String timestamp) {

        // Null kontrolleri ve güvenli değer atama
        if (solarVoltage != null) {
            solarVoltageText.setText(String.format(Locale.getDefault(), "Voltaj: %.1fV", solarVoltage));
        }

        if (batteryVoltage != null && chargePercentage != null) {
            batteryVoltageText.setText(String.format(Locale.getDefault(), "Voltaj: %.1fV", batteryVoltage));
            batteryPercentageText.setText(String.format(Locale.getDefault(), "Şarj: %d%%", chargePercentage));
        }

        if (chargeCurrent != null) {
            chargeCurrentText.setText(String.format(Locale.getDefault(), "Akım: %.0fmA", chargeCurrent));
        }

        if (systemStatus != null) {
            systemStatusText.setText("Durum: " + ("ON".equals(systemStatus) ? "Çalışıyor" : "Kapalı"));
        }

        // Zaman damgası güncelle
        SimpleDateFormat sdf = new SimpleDateFormat("HH:mm:ss", Locale.getDefault());
        lastUpdateText.setText("Son güncelleme: " + sdf.format(new Date()));
    }
}