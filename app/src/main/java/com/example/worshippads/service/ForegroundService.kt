package com.example.worshippads.service

import com.example.worshippads.audio.NativeAudioEngine

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.Service
import android.content.Intent
import android.os.IBinder
import androidx.core.app.NotificationCompat

class ForegroundService : Service() {

    companion object {
        private const val CHANNEL_ID = "worship_pads_playback"
        private const val NOTIFICATION_ID = 1001
    }

    private var isForegroundStarted = false

    override fun onCreate() {
        super.onCreate()
        createNotificationChannel()
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        if (!isForegroundStarted) {
            val notification = buildNotification()
            startForeground(NOTIFICATION_ID, notification)
            isForegroundStarted = true
        }
        NativeAudioEngine.start()
        return START_STICKY
    }

    override fun onDestroy() {
        NativeAudioEngine.stop()
        if (isForegroundStarted) {
            stopForeground(Service.STOP_FOREGROUND_REMOVE)
            isForegroundStarted = false
        }
        super.onDestroy()
    }

    override fun onBind(intent: Intent?): IBinder? = null

    private fun createNotificationChannel() {
        val channel = NotificationChannel(
            CHANNEL_ID,
            "Worship Pad Playback",
            NotificationManager.IMPORTANCE_LOW
        )
        val manager = getSystemService(NotificationManager::class.java)
        manager.createNotificationChannel(channel)
    }

    private fun buildNotification(): Notification {
        return NotificationCompat.Builder(this, CHANNEL_ID)
            .setContentTitle("Worship Pads")
            .setContentText("Playback service running")
            .setSmallIcon(android.R.drawable.ic_media_play)
            .setOngoing(true)
            .setForegroundServiceBehavior(NotificationCompat.FOREGROUND_SERVICE_IMMEDIATE)
            .setCategory(NotificationCompat.CATEGORY_SERVICE)
            .build()
    }
}
