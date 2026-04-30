package com.example.habhab

import android.media.MediaPlayer
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Environment
import android.os.Handler
import android.os.Looper
import android.widget.SeekBar
import android.widget.Toast
import androidx.activity.result.contract.ActivityResultContracts
import androidx.appcompat.app.AppCompatActivity
import com.example.habhab.databinding.ActivityMediaPlayerBinding
import java.io.File
import kotlin.math.ln

class MediaPlayerActivity : AppCompatActivity() {
    private lateinit var binding: ActivityMediaPlayerBinding
    private var mediaPlayer: MediaPlayer? = null
    private val handler = Handler(Looper.getMainLooper())
    private var trackUri: Uri? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMediaPlayerBinding.inflate(layoutInflater)
        setContentView(binding.root)

        requestPermissions()

        binding.seekBarVolume.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(seekBar: SeekBar?, progress: Int, fromUser: Boolean) {
                val vol = progress.toFloat() / 100f
                mediaPlayer?.setVolume(vol, vol)
            }
            override fun onStartTrackingTouch(seekBar: SeekBar?) {}
            override fun onStopTrackingTouch(seekBar: SeekBar?) {}
        })

        binding.seekBarProgress.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(seekBar: SeekBar?, progress: Int, fromUser: Boolean) {
                if (fromUser) {
                    mediaPlayer?.seekTo(progress)
                }
            }
            override fun onStartTrackingTouch(seekBar: SeekBar?) {}
            override fun onStopTrackingTouch(seekBar: SeekBar?) {}
        })

        binding.btnPlay.setOnClickListener { playTrack() }
        binding.btnPause.setOnClickListener { pauseTrack() }

        updateSeekBar()
    }

    private fun playTrack() {
        if (mediaPlayer == null && trackUri != null) {
            mediaPlayer = MediaPlayer.create(this, trackUri)

            val progress = binding.seekBarVolume.progress
            val volume = (1 - ln((100 - progress).toDouble() / 100 + 1) / ln(101.0)).toFloat()
            mediaPlayer?.setVolume(volume, volume)

            mediaPlayer?.setOnCompletionListener {
                mediaPlayer?.release()
                mediaPlayer = null
                binding.seekBarProgress.progress = 0
            }
            binding.seekBarProgress.max = mediaPlayer?.duration ?: 0
        }

        if (mediaPlayer?.isPlaying == false) {
            mediaPlayer?.start()
            Toast.makeText(this, "Воспроизведение", Toast.LENGTH_SHORT).show()
        }
    }

    private fun pauseTrack() {
        if (mediaPlayer?.isPlaying == true) {
            mediaPlayer?.pause()
            Toast.makeText(this, "Пауза", Toast.LENGTH_SHORT).show()
        }
    }

    private fun updateSeekBar() {
        val runnable = object : Runnable {
            override fun run() {
                mediaPlayer?.let {
                    if (it.isPlaying) {
                        binding.seekBarProgress.progress = it.currentPosition
                    }
                }
                handler.postDelayed(this, 100)
            }
        }
        handler.post(runnable)
    }

    private fun requestPermissions() {
        val permission = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            android.Manifest.permission.READ_MEDIA_AUDIO
        } else {
            android.Manifest.permission.READ_EXTERNAL_STORAGE
        }

        val requestPermissionLauncher = registerForActivityResult(
            ActivityResultContracts.RequestPermission()
        ) { isGranted: Boolean ->
            if (isGranted) {
                findMusicFiles()
            } else {
                Toast.makeText(this, "Нет доступа к файлам", Toast.LENGTH_LONG).show()
            }
        }
        requestPermissionLauncher.launch(permission)
    }

    private fun findMusicFiles() {
        val musicDir = Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_MUSIC)

        if (musicDir.exists() && musicDir.isDirectory) {
            val files = musicDir.listFiles { file ->
                file.isFile && file.extension.equals("mp3", ignoreCase = true)
            }

            val trackListText = files?.joinToString(separator = "\n") { it.name } ?: "Нет MP3 файлов."
            binding.tvTrackList.text = trackListText

            trackUri = files?.firstOrNull()?.let { Uri.fromFile(it) }
            binding.tvCurrentTrack.text = "Текущий трек: ${files?.firstOrNull()?.name ?: "Нет"}"

        } else {
            binding.tvTrackList.text = "Папка Music не найдена."
        }
    }

    override fun onPause() {
        super.onPause()
        pauseTrack()
    }

    override fun onDestroy() {
        super.onDestroy()
        mediaPlayer?.release()
        mediaPlayer = null
        handler.removeCallbacksAndMessages(null)
    }
}