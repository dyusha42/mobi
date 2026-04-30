package com.example.habhab.services

import android.app.*
import android.content.Intent
import android.os.IBinder
import androidx.core.app.NotificationCompat
import com.example.habhab.data.LocationData
import com.example.habhab.supp.FileHelper
import com.google.android.gms.location.*
//ШД эг
class LocationTrackingService : Service() {
    private lateinit var client: FusedLocationProviderClient

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {


        val chan = NotificationChannel("loc_service", "GPS Tracking", NotificationManager.IMPORTANCE_LOW)
        getSystemService(NotificationManager::class.java).createNotificationChannel(chan)                      //not

        val notification = NotificationCompat.Builder(this, "loc_service")
            .setContentTitle("Запись координат...")
            .setSmallIcon(android.R.drawable.ic_menu_mylocation)
            .build()


        startForeground(1, notification)

        client = LocationServices.getFusedLocationProviderClient(this)                             //запрос
        val request = LocationRequest.Builder(Priority.PRIORITY_HIGH_ACCURACY, 5000).build()

        try {                                                                                                   //подписка на обновления GPS
            client.requestLocationUpdates(request, object : LocationCallback() {
                override fun onLocationResult(result: LocationResult) {
                    result.lastLocation?.let {
                        val data = LocationData(it.latitude, it.longitude, it.altitude, it.time)
                        FileHelper.saveToJson(this@LocationTrackingService, data)
                    }
                }
            }, mainLooper)
        } catch (e: SecurityException) { }

        return START_STICKY
    }

    override fun onBind(intent: Intent?): IBinder? = null
}