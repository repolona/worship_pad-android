package com.example.worshippads.audio

object NativeAudioEngine {
    init {
        System.loadLibrary("native-lib")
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
}
