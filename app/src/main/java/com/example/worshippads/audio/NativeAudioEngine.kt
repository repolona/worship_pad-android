package com.example.worshippads.audio

import android.content.res.AssetManager

object NativeAudioEngine {
    init {
        System.loadLibrary("native-lib")
    }

    fun setAssetManager(manager: AssetManager) {
        nativeSetAssetManager(manager)
    }

    fun loadLayerAsset(
        layer: Int,
        assetPath: String,
        loopStartSeconds: Float = 0f,
        loopEndSeconds: Float = 0f
    ): Boolean {
        return nativeLoadLayerAsset(layer, assetPath, loopStartSeconds, loopEndSeconds)
    }

    external fun start(): Boolean
    external fun stop(): Boolean
    external fun pause(): Boolean
    external fun resume(): Boolean

    external fun setGain(layer: Int, value: Float)
    external fun setPan(layer: Int, value: Float)
    external fun setReverbSend(layer: Int, value: Float)
    external fun setFadeTarget(layer: Int, value: Float)
    external fun setCrossfadeTarget(layer: Int, value: Float)

    private external fun nativeSetAssetManager(assetManager: AssetManager?)
    private external fun nativeLoadLayerAsset(
        layer: Int,
        assetPath: String,
        loopStartSeconds: Float,
        loopEndSeconds: Float
    ): Boolean
}
