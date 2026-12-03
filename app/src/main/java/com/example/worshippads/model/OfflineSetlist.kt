package com.example.worshippads.model

data class OfflineSetlist(
    val id: String,
    val name: String,
    val pads: List<Pad>
)
