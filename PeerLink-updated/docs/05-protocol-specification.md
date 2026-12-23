# PeerLink Wire Format — Sprint 4 Additions

- `0x30 CHUNK_STORE`: file_id (u16 len + UTF-8), chunk_index u32, chunk_id (u16 len + UTF-8), data_len u32, raw bytes.
- `0x31 CHUNK_STORED`: chunk_id (u16 len + UTF-8), status u8 (`0` = OK).
- `0x32 INDEX_SYNC`: file_count u16 followed by entries (`file_id`, `file_name`, `total_size` u64, `chunk_count` u16, and each chunk's `chunk_id`, `chunk_index` u32, `holder_peer_ids`).
