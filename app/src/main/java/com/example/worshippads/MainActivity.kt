package com.example.worshippads

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat
import com.example.worshippads.audio.NativeAudioEngine
import com.example.worshippads.databinding.ActivityMainBinding
import com.example.worshippads.model.OfflineSetlist
import com.example.worshippads.model.Pad
import com.example.worshippads.service.ForegroundService

class MainActivity : AppCompatActivity() {

    companion object {
        private const val REQUEST_POST_NOTIFICATIONS = 1001
        private const val DEMO_PAD_ASSET_PATH = "pads/pad_demo.wav"
    }

    private lateinit var binding: ActivityMainBinding

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        NativeAudioEngine.setAssetManager(assets)
        loadOfflineDemoSetlist()

        binding.buttonStart.setOnClickListener { startPlaybackService() }
        binding.buttonPause.setOnClickListener { NativeAudioEngine.pause() }
        binding.buttonResume.setOnClickListener { NativeAudioEngine.resume() }
        binding.buttonStop.setOnClickListener { stopPlaybackService() }
    }

    private fun loadOfflineDemoSetlist() {
        val demoPad = Pad(
            id = "pad_demo_1",
            name = "Demo Pad",
            audioAssetPath = DEMO_PAD_ASSET_PATH,
            orderIndex = 0,
            loopStartSeconds = 0f,
            loopEndSeconds = 0f
        )
        val demoSetlist = OfflineSetlist(
            id = "setlist_demo_1",
            name = "Offline Demo Set",
            pads = listOf(demoPad),
            songKey = "C",
            bpm = 72f,
            padOrder = listOf(demoPad.id)
        )

        if (!NativeAudioEngine.loadLayerAsset(0, DEMO_PAD_ASSET_PATH, 0f, 0f)) {
            Toast.makeText(
                this,
                "Demo pad asset is not bundled yet. UI wiring is active.",
                Toast.LENGTH_SHORT
            ).show()
        } else {
            Toast.makeText(
                this,
                "Loaded: ${demoSetlist.name} (${demoSetlist.pads.size} pad)",
                Toast.LENGTH_SHORT
            ).show()
        }
    }

    private fun startPlaybackService() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            val hasNotificationPermission = ContextCompat.checkSelfPermission(
                this,
                Manifest.permission.POST_NOTIFICATIONS
            ) == PackageManager.PERMISSION_GRANTED

            if (!hasNotificationPermission) {
                ActivityCompat.requestPermissions(
                    this,
                    arrayOf(Manifest.permission.POST_NOTIFICATIONS),
                    REQUEST_POST_NOTIFICATIONS
                )
                return
            }
        }

        val intent = Intent(this, ForegroundService::class.java)
        ContextCompat.startForegroundService(this, intent)
    }

    private fun stopPlaybackService() {
        stopService(Intent(this, ForegroundService::class.java))
    }
}
