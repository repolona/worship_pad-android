package com.example.worshippads.model

data class Pad(
    val id: String,
    val name: String,
    val audioAssetPath: String? = null,
    val volume: Float = 1.0f,
    val isLooping: Boolean = true,
    val gain: Float = 1.0f,
    val pan: Float = 0.0f,
    val reverbSend: Float = 0.0f,
    val fadeTarget: Float = 1.0f,
    val crossfadeTarget: Float = 1.0f,
    val isMuted: Boolean = false,
    val audioFormat: String? = null,
    val loopStartSeconds: Float = 0f,
    val loopEndSeconds: Float = 0f,
    val orderIndex: Int = 0
)
