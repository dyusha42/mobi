package com.example.habhab.ui.theme
import android.Manifest
import android.content.Intent
import android.os.Bundle
import android.widget.Toast
import androidx.activity.result.contract.ActivityResultContracts
import androidx.appcompat.app.AppCompatActivity
import com.example.habhab.databinding.ActivityLocationBinding
import com.example.habhab.services.LocationTrackingService
import com.google.android.gms.location.LocationServices


class LocationActivity : AppCompatActivity() {

    private lateinit var binding: ActivityLocationBinding

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        try {
            binding = ActivityLocationBinding.inflate(layoutInflater)
            setContentView(binding.root)
        } catch (e: Exception) {
            Toast.makeText(this, "Ошибка разметки: проверьте activity_location.xml", Toast.LENGTH_LONG).show()
            return
        }

        val permissionLauncher = registerForActivityResult(
            ActivityResultContracts.RequestMultiplePermissions()
        ) { results ->
            if (results.values.all { it }) {
                updateCurrentLocation()
            } else {
                Toast.makeText(this, "Нужны разрешения для GPS", Toast.LENGTH_SHORT).show()
            }
        }

        permissionLauncher.launch(arrayOf(
            Manifest.permission.ACCESS_FINE_LOCATION,
            Manifest.permission.ACCESS_COARSE_LOCATION
        ))

        binding.btnStartService.setOnClickListener {
            val intent = Intent(this, LocationTrackingService::class.java)
            startForegroundService(intent)
            Toast.makeText(this, "Сервис запущен!", Toast.LENGTH_SHORT).show()
        }
    }

    private fun updateCurrentLocation() {
        try {
            LocationServices.getFusedLocationProviderClient(this)
                .lastLocation.addOnSuccessListener { loc ->
                    loc?.let {
                        binding.tvLatitude.text = "Широта: ${it.latitude}"
                        binding.tvLongitude.text = "Долгота: ${it.longitude}"
                        binding.tvAltitude.text = "Высота: ${it.altitude}"
                        binding.tvTime.text = "Время (Unix): ${it.time}"
                    }
                }
        } catch (e: SecurityException) { }
    }
}