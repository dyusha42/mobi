package com.example.habhab.activities

import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.widget.Button
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import com.example.habhab.R
import org.zeromq.SocketType
import org.zeromq.ZContext
import org.zeromq.ZMQ

class ZmqActivity : AppCompatActivity() {
    private lateinit var tvStatus: TextView
    private lateinit var btnSend: Button
    private val handler = Handler(Looper.getMainLooper())

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_zmq)

        tvStatus = findViewById(R.id.tvStatus)
        btnSend = findViewById(R.id.btnSend)

        btnSend.setOnClickListener {
            startExternalClient()
        }
    }

    private fun startExternalClient() {
        Thread {
            try {
                ZContext().use { context ->
                    val socket = context.createSocket(SocketType.REQ)

                    socket.connect("tcp://192.168.0.16:5556")

                    val request = "Hello from Android!"
                    socket.send(request.toByteArray(ZMQ.CHARSET), 0)

                    val reply = socket.recv(0)
                    if (reply != null) {
                        val response = String(reply, ZMQ.CHARSET)
                        handler.post { tvStatus.text = "Сервер: $response" }
                    }
                }
            } catch (e: Exception) {
                handler.post { tvStatus.text = "Ошибка: ${e.message}" }
            }
        }.start()
    }
}