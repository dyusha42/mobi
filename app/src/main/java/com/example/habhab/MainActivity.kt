package com.example.habhab

import android.content.Intent
import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity
import com.example.habhab.databinding.ActivityMainBinding
// Импортируй класс, если он в другой папке (например .activities.ZmqActivity)
import com.example.habhab.activities.ZmqActivity

class MainActivity : AppCompatActivity() {
    private lateinit var binding: ActivityMainBinding

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        binding.bGoToLocation.setOnClickListener {
            val intent = Intent(this, com.example.habhab.ui.theme.LocationActivity::class.java)
            startActivity(intent)
        }

        binding.bGoToCalc.setOnClickListener {
            val intent = Intent(this, CalculatorActivity::class.java)
            startActivity(intent)
        }

        binding.bGoToPlayer.setOnClickListener {
            val intent = Intent(this, MediaPlayerActivity::class.java)
            startActivity(intent)
        }

        binding.bGoToZmq.setOnClickListener {
            val intent = Intent(this, ZmqActivity::class.java)
            startActivity(intent)
        }
    }
}