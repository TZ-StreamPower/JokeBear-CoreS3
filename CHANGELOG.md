# Changelog

## 0.1.0
- Initial CoreS3 port: all 11 animation rows / 74 frames of the original pet.
- Pillow asset converter (`tools/convert_assets.py`) producing RGB565 frames + metadata.
- PSRAM back-buffered, non-blocking playback; random state transitions; tap to wave/jump.
- Frames embedded in firmware flash; custom 12 MB app partition table.
