package com.example.worshippads.model

data class Pad(
    val id: String,
    val name: String,
    val audioAssetPath: String? = null,
    val volume: Float = 1.0f,
    val isLooping: Boolean = true
)
