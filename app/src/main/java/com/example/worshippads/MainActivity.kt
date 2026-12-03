package com.example.worshippads

import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity
import com.example.worshippads.databinding.ActivityMainBinding

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding

    init {
        System.loadLibrary("native-lib")
    }

    private external fun stringFromJNI(): String

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        binding.textGreeting.text = stringFromJNI()
    }
}
