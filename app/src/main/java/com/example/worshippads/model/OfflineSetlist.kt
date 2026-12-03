package com.example.worshippads.model

data class OfflineSetlist(
    val id: String,
    val name: String,
    val pads: List<Pad> = emptyList(),
    val createdAtMillis: Long = 0L,
    val updatedAtMillis: Long = 0L,
    val songKey: String? = null,
    val mode: String? = null,
    val bpm: Float? = null,
    val padPresetReference: String? = null,
    val padOrder: List<String> = emptyList()
)
