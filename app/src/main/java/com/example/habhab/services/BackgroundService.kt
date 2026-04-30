package com.example.habhab.services

import android.Manifest
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.Service
import android.content.Intent
import android.content.pm.PackageManager
import android.location.Location
import android.os.IBinder
import android.os.Looper
import android.telephony.CellIdentityNr
import android.telephony.CellInfo
import android.telephony.CellInfoGsm
import android.telephony.CellInfoLte
import android.telephony.CellInfoNr
import android.telephony.CellSignalStrengthNr
import android.telephony.TelephonyManager
import android.util.Log
import androidx.annotation.RequiresPermission
import androidx.core.app.ActivityCompat
import androidx.core.app.NotificationCompat
import com.example.habhab.R
import com.google.android.gms.location.FusedLocationProviderClient
import com.google.android.gms.location.LocationCallback
import com.google.android.gms.location.LocationRequest
import com.google.android.gms.location.LocationResult
import com.google.android.gms.location.LocationServices
import com.google.android.gms.location.Priority
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch
import org.json.JSONArray
import org.json.JSONObject
import org.zeromq.SocketType
import org.zeromq.ZContext

class BackgroundService : Service() {

    private val LOG_TAG = "BG_SERVICE"
    private val serviceJob = SupervisorJob()
    private val serviceScope = CoroutineScope(Dispatchers.IO + serviceJob)

    private lateinit var fusedLocationClient: FusedLocationProviderClient
    private lateinit var telephonyManager: TelephonyManager

    private var locationCallback: LocationCallback? = null

    private val serverIp = "10.0.2.2"
    private val channelId = "zmq_location_channel"

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onCreate() {
        super.onCreate()
        fusedLocationClient = LocationServices.getFusedLocationProviderClient(this)
        telephonyManager = getSystemService(TELEPHONY_SERVICE) as TelephonyManager
        createNotificationChannel()
        Log.d(LOG_TAG, "Service Created")
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        startForeground(1, buildNotification())
        startLocationUpdates()
        return START_STICKY
    }

    @RequiresPermission(allOf = [Manifest.permission.ACCESS_FINE_LOCATION, Manifest.permission.ACCESS_COARSE_LOCATION])
    private fun startLocationUpdates() {
        if (!hasLocationPermission()) {
            Log.e(LOG_TAG, "No Location Permission")
            return
        }

        if (locationCallback != null) {
            return
        }

        val request = LocationRequest.Builder(Priority.PRIORITY_HIGH_ACCURACY, 2000L)
            .setMinUpdateIntervalMillis(1000L)
            .setWaitForAccurateLocation(false)
            .build()

        locationCallback = object : LocationCallback() {
            override fun onLocationResult(result: LocationResult) {
                val location = result.lastLocation ?: return
                val cellJson = collectCellInfo()
                sendToCppServer(location, cellJson)
            }
        }

        if (ActivityCompat.checkSelfPermission(
                this,
                Manifest.permission.ACCESS_FINE_LOCATION
            ) != PackageManager.PERMISSION_GRANTED && ActivityCompat.checkSelfPermission(
                this,
                Manifest.permission.ACCESS_COARSE_LOCATION
            ) != PackageManager.PERMISSION_GRANTED
        ) {
            return
        }
        fusedLocationClient.requestLocationUpdates(
            request,
            locationCallback as LocationCallback,
            Looper.getMainLooper()
        )

        Log.d(LOG_TAG, "Location updates started")
    }

    private fun stopLocationUpdates() {
        val callback = locationCallback ?: return
        fusedLocationClient.removeLocationUpdates(callback)
        locationCallback = null
        Log.d(LOG_TAG, "Location updates stopped")
    }

    private fun hasLocationPermission(): Boolean {
        val fine = ActivityCompat.checkSelfPermission(
            this,
            Manifest.permission.ACCESS_FINE_LOCATION
        ) == PackageManager.PERMISSION_GRANTED

        val coarse = ActivityCompat.checkSelfPermission(
            this,
            Manifest.permission.ACCESS_COARSE_LOCATION
        ) == PackageManager.PERMISSION_GRANTED

        return fine || coarse
    }

    private fun hasPhonePermission(): Boolean {
        return ActivityCompat.checkSelfPermission(
            this,
            Manifest.permission.READ_PHONE_STATE
        ) == PackageManager.PERMISSION_GRANTED
    }

    @RequiresPermission(Manifest.permission.ACCESS_FINE_LOCATION)
    private fun collectCellInfo(): JSONArray {
        val result = JSONArray()

        if (!hasLocationPermission() || !hasPhonePermission()) {
            return result
        }

        val cellInfoList: List<CellInfo> = telephonyManager.allCellInfo ?: return result

        for (cell in cellInfoList) {
            val obj = JSONObject()
            try {
                when (cell) {
                    is CellInfoLte -> {
                        val id = cell.cellIdentity
                        val sig = cell.cellSignalStrength
                        obj.put("type", "LTE")
                        obj.put("mcc", id.mccString ?: "")
                        obj.put("mnc", id.mncString ?: "")
                        obj.put("pci", id.pci)
                        obj.put("tac", id.tac)
                        obj.put("earfcn", id.earfcn)
                        obj.put("rsrp", sig.rsrp)
                        obj.put("rsrq", sig.rsrq)
                        obj.put("rssi", sig.rssi)
                        obj.put("rssnr", sig.rssnr)
                        obj.put("ta", sig.timingAdvance)
                    }

                    is CellInfoGsm -> {
                        val id = cell.cellIdentity
                        val sig = cell.cellSignalStrength
                        obj.put("type", "GSM")
                        obj.put("mcc", id.mccString ?: "")
                        obj.put("mnc", id.mncString ?: "")
                        obj.put("lac", id.lac)
                        obj.put("dbm", sig.dbm)
                    }

                    is CellInfoNr -> {
                        val id = cell.cellIdentity as CellIdentityNr
                        val sig = cell.cellSignalStrength as CellSignalStrengthNr
                        obj.put("type", "NR")
                        obj.put("mcc", id.mccString ?: "")
                        obj.put("mnc", id.mncString ?: "")
                        obj.put("pci", id.pci)
                        obj.put("tac", id.tac)
                        obj.put("nrarfcn", id.nrarfcn)
                        obj.put("ssRsrp", sig.ssRsrp)
                        obj.put("ssRsrq", sig.ssRsrq)
                        obj.put("ssSinr", sig.ssSinr)
                    }

                    else -> {
                        continue
                    }
                }

                obj.put("registered", cell.isRegistered)
                result.put(obj)
            } catch (e: Exception) {
                Log.e(LOG_TAG, "Error parsing cell: ${e.message}")
            }
        }

        return result
    }

    private fun sendToCppServer(location: Location, cellInfo: JSONArray) {
        serviceScope.launch {
            try {
                val json = JSONObject().apply {
                    put("lat", location.latitude)
                    put("lon", location.longitude)
                    put("alt", location.altitude)
                    put("accuracy", location.accuracy)
                    put("time", location.time)
                    put("cells", cellInfo)
                }

                ZContext().use { context ->
                    val socket = context.createSocket(SocketType.REQ)
                    socket.sendTimeOut = 1500
                    socket.receiveTimeOut = 1500
                    socket.connect("tcp://$serverIp:5557")

                    val sent = socket.send(json.toString())
                    if (!sent) {
                        Log.e(LOG_TAG, "Send failed")
                        return@use
                    }

                    val reply = socket.recvStr()
                    Log.d(LOG_TAG, "Server reply: $reply")
                }
            } catch (e: Exception) {
                Log.e(LOG_TAG, "ZMQ Error: ${e.message}", e)
            }
        }
    }

    private fun createNotificationChannel() {
        val channel = NotificationChannel(
            channelId,
            "ZMQ Location Service",
            NotificationManager.IMPORTANCE_LOW
        )
        val manager = getSystemService(NotificationManager::class.java)
        manager.createNotificationChannel(channel)
    }

    private fun buildNotification() =
        NotificationCompat.Builder(this, channelId)
            .setContentTitle("ZMQ Telemetry")
            .setContentText("Sending GPS data to desktop server")
            .setSmallIcon(R.mipmap.ic_launcher)
            .setOngoing(true)
            .build()

    override fun onDestroy() {
        stopLocationUpdates()
        serviceJob.cancel()
        super.onDestroy()
        Log.d(LOG_TAG, "Service Destroyed")
    }
}