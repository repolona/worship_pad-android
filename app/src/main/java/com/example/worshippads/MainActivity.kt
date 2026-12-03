package com.example.worshippads

import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity
import com.example.worshippads.audio.NativeAudioEngine
import com.example.worshippads.databinding.ActivityMainBinding

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        binding.buttonStart.setOnClickListener { NativeAudioEngine.start() }
        binding.buttonPause.setOnClickListener { NativeAudioEngine.pause() }
        binding.buttonResume.setOnClickListener { NativeAudioEngine.resume() }
        binding.buttonStop.setOnClickListener { NativeAudioEngine.stop() }
    }
}
