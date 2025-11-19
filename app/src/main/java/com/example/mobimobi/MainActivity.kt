package com.example.mobimobi

import android.os.Bundle
import androidx.activity.enableEdgeToEdge
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import com.example.mobimobi.databinding.ActivityMainBinding


class MainActivity : AppCompatActivity() {
    private lateinit var binding: ActivityMainBinding
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        enableEdgeToEdge()
        setContentView(binding.root)
        ViewCompat.setOnApplyWindowInsetsListener(findViewById(R.id.main)) { v, insets ->
            val systemBars = insets.getInsets(WindowInsetsCompat.Type.systemBars())
            v.setPadding(systemBars.left, systemBars.top, systemBars.right, systemBars.bottom)
            insets
        }
        binding.butt2.setOnClickListener { texttexttext("0") }
        binding.butt7.setOnClickListener { texttexttext("1") }
        binding.butt6.setOnClickListener { texttexttext("2")}
        binding.butt5.setOnClickListener { texttexttext("3")}
        binding.butt11.setOnClickListener { texttexttext("4")}
        binding.butt10.setOnClickListener { texttexttext("5")}
        binding.butt9.setOnClickListener { texttexttext("6")}
        binding.butt15.setOnClickListener { texttexttext("7")}
        binding.butt14.setOnClickListener { texttexttext("8")}
        binding.butt13.setOnClickListener { texttexttext("9")}

        binding.butt4.setOnClickListener { texttexttext("-")}
        binding.butt8.setOnClickListener { texttexttext("+")}
        binding.butt12.setOnClickListener { texttexttext("*")}
        binding.butt0.setOnClickListener { texttexttext("/")}
        binding.butt1.setOnClickListener { texttexttext("+")}
        binding.butt3.setOnClickListener { texttexttext(",")}

        binding.butt18.setOnClickListener {
            binding.mathethem.text = ""
            binding.result.text = ""
        }

        binding.butt17.setOnClickListener {
            val str = binding.mathethem.text.toString()
            if(str.isNotEmpty()) {
                binding.mathethem.text = str.substring(0, str.length - 1)
            }
        }

        binding.butt16.setOnClickListener {
            val expression = binding.mathethem.text.toString()
            val result = calculator(expression)
            binding.result.text = result
        }
    }
    
    fun texttexttext(str: String){
        binding.mathethem.append(str)
    }

    private fun calculator(expr: String): String {
        try {
            val operator = listOf('+', '-', '*', '/').firstOrNull { expr.contains(it) }
                ?: return "Ошибка"

            val parts = expr.split(operator)
            if (parts.size != 2) return "Ошибка"

            val a = parts[0].replace(',', '.').toDoubleOrNull() ?: return "Ошибка"
            val b = parts[1].replace(',', '.').toDoubleOrNull() ?: return "Ошибка"

            val res = when (operator) {
                '+' -> a + b
                '-' -> a - b
                '*' -> a * b
                '/' -> if (b != 0.0) a / b else return "Деление на 0"
                else -> return "Ошибка"
            }

            return if (res % 1.0 == 0.0) res.toInt().toString() else res.toString()
        } catch (e: Exception) {
            return "Ошибка"
        }
    }
}