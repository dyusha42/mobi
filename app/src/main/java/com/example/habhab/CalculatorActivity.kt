package com.example.habhab

import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity
import com.example.habhab.databinding.ActivityCalcuBinding

class CalculatorActivity : AppCompatActivity() {
    private lateinit var binding: ActivityCalcuBinding

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityCalcuBinding.inflate(layoutInflater)
        setContentView(binding.root)

        binding.butt2.setOnClickListener { appendText("0") }
        binding.butt7.setOnClickListener { appendText("1") }
        binding.butt6.setOnClickListener { appendText("2") }
        binding.butt5.setOnClickListener { appendText("3") }
        binding.butt11.setOnClickListener { appendText("4") }
        binding.butt10.setOnClickListener { appendText("5") }
        binding.butt9.setOnClickListener { appendText("6") }
        binding.butt15.setOnClickListener { appendText("7") }
        binding.butt14.setOnClickListener { appendText("8") }
        binding.butt13.setOnClickListener { appendText("9") }

        binding.butt4.setOnClickListener { appendText("-") }
        binding.butt8.setOnClickListener { appendText("+") }
        binding.butt12.setOnClickListener { appendText("*") }
        binding.butt0.setOnClickListener { appendText("/") }
        binding.butt3.setOnClickListener { appendText(",") }

        binding.butt18.setOnClickListener {
            binding.mathethem.text = ""
            binding.result.text = ""
        }

        binding.butt17.setOnClickListener {
            val str = binding.mathethem.text.toString()
            if (str.isNotEmpty()) binding.mathethem.text = str.dropLast(1)
        }

        binding.butt16.setOnClickListener {
            val expression = binding.mathethem.text.toString()
            binding.result.text = calculate(expression)
        }
    }

    private fun appendText(s: String) {
        binding.mathethem.append(s)
    }

    private fun calculate(expr: String): String {
        try {
            val operator = listOf('+', '-', '*', '/').firstOrNull { expr.contains(it) } ?: return "Ошибка"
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
