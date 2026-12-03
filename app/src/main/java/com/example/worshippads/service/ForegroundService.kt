package com.example.worshippads.service

import com.example.worshippads.audio.NativeAudioEngine

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.Service
import android.content.Intent
import android.media.AudioAttributes
import android.media.AudioFocusRequest
import android.media.AudioManager
import android.media.session.MediaSession
import android.media.session.PlaybackState
import android.os.Build
import android.os.Handler
import android.os.IBinder
import android.os.Looper
import androidx.core.app.NotificationCompat

class ForegroundService : Service() {

    companion object {
        private const val CHANNEL_ID = "worship_pads_playback"
        private const val NOTIFICATION_ID = 1001
        private const val MEDIA_SESSION_TAG = "WorshipPads"
    }

    private var isForegroundStarted = false
    private var audioFocusGranted = false

    private lateinit var audioManager: AudioManager
    private var audioFocusRequest: Any? = null
    private var mediaSession: MediaSession? = null

    private val focusChangeListener = AudioManager.OnAudioFocusChangeListener { focusChange ->
        when (focusChange) {
            AudioManager.AUDIOFOCUS_LOSS -> {
                NativeAudioEngine.pause()
                updatePlaybackState(PlaybackState.STATE_PAUSED)
            }
            AudioManager.AUDIOFOCUS_LOSS_TRANSIENT -> {
                NativeAudioEngine.pause()
                updatePlaybackState(PlaybackState.STATE_PAUSED)
            }
            AudioManager.AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK -> {
                NativeAudioEngine.pause()
                updatePlaybackState(PlaybackState.STATE_PAUSED)
            }
            AudioManager.AUDIOFOCUS_GAIN -> {
                NativeAudioEngine.resume()
                updatePlaybackState(PlaybackState.STATE_PLAYING)
            }
        }
    }

    override fun onCreate() {
        super.onCreate()
        createNotificationChannel()
        audioManager = getSystemService(AudioManager::class.java)
        initializeMediaSession()
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        if (!isForegroundStarted) {
            val notification = buildNotification()
            startForeground(NOTIFICATION_ID, notification)
            isForegroundStarted = true
        }

        requestAudioFocusIfNeeded()
        NativeAudioEngine.start()
        updatePlaybackState(PlaybackState.STATE_PLAYING)
        return START_STICKY
    }

    override fun onDestroy() {
        abandonAudioFocus()
        releaseMediaSession()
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

    private fun initializeMediaSession() {
        mediaSession = MediaSession(this, MEDIA_SESSION_TAG).apply {
            setCallback(object : MediaSession.Callback() {
                override fun onPause() {
                    NativeAudioEngine.pause()
                    updatePlaybackState(PlaybackState.STATE_PAUSED)
                }

                override fun onPlay() {
                    requestAudioFocusIfNeeded()
                    NativeAudioEngine.resume()
                    updatePlaybackState(PlaybackState.STATE_PLAYING)
                }

                override fun onStop() {
                    stopSelf()
                }
            })
            isActive = true
        }
    }

    private fun requestAudioFocusIfNeeded() {
        if (audioFocusGranted) return

        val result = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val focusRequest = AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
                .setAudioAttributes(
                    AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_MEDIA)
                        .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                        .build()
                )
                .setOnAudioFocusChangeListener(focusChangeListener, Handler(Looper.getMainLooper()))
                .build()
            audioFocusRequest = focusRequest
            audioManager.requestAudioFocus(focusRequest)
        } else {
            @Suppress("DEPRECATION")
            audioManager.requestAudioFocus(
                focusChangeListener,
                AudioManager.STREAM_MUSIC,
                AudioManager.AUDIOFOCUS_GAIN
            )
        }

        audioFocusGranted = result == AudioManager.AUDIOFOCUS_REQUEST_GRANTED
    }

    private fun abandonAudioFocus() {
        if (!audioFocusGranted) return

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val request = audioFocusRequest
            if (request is AudioFocusRequest) {
                audioManager.abandonAudioFocusRequest(request)
            }
        } else {
            @Suppress("DEPRECATION")
            audioManager.abandonAudioFocus(focusChangeListener)
        }

        audioFocusGranted = false
        audioFocusRequest = null
    }

    private fun releaseMediaSession() {
        mediaSession?.release()
        mediaSession = null
    }

    private fun updatePlaybackState(state: Int) {
        val playbackState = PlaybackState.Builder()
            .setActions(
                PlaybackState.ACTION_PLAY or
                    PlaybackState.ACTION_PAUSE or
                    PlaybackState.ACTION_STOP
            )
            .setState(state, PlaybackState.PLAYBACK_POSITION_UNKNOWN, 1.0f)
            .build()
        mediaSession?.setPlaybackState(playbackState)
    }
}
