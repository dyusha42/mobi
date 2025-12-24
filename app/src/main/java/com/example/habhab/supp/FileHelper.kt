package com.example.habhab.supp

import android.content.Context
import com.example.habhab.data.LocationData
import com.google.gson.Gson
import java.io.File

object FileHelper {
    fun saveToJson(context: Context, data: LocationData) {
        val file = File(context.filesDir, "locations.json")
        val json = Gson().toJson(data) + "\n"
        file.appendText(json)
    }
}