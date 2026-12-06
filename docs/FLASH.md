# AbussWatch v0.0.1-alpha — StopWatch test guide

Target: M5Stack StopWatch C152, ESP32-S3, 16 MB flash and 8 MB PSRAM. Only flash this model. This is an experimental build, not a hardware-verified release.

## Source build (recommended)
Install PlatformIO Core, connect USB data cable, then run:

```sh
pio run -e m5stack-stopwatch
pio device list
pio run -e m5stack-stopwatch -t upload
pio device monitor -b 115200
```

If no serial device appears, follow the official StopWatch download-mode instructions:
https://docs.m5stack.com/en/core/StopWatch

## CI artifact
Only download the artifact from a **successful** build for the desired commit:
https://github.com/souten-yd/AbussWatch/actions

The ZIP contains bootloader.bin, partitions.bin, boot_app0.bin, firmware.bin and SHA256SUMS. On Linux, verify with `sha256sum -c SHA256SUMS`. A firmware.bin alone is not a full flash image. Prefer PlatformIO upload when using source.

Advanced manual flashing with esptool 4.x (replace PORT with the actual serial port):
```sh
python -m pip install 'esptool>=4.8,<5'
python -m esptool --chip esp32s3 --port PORT flash_id
python -m esptool --chip esp32s3 --port PORT read_flash 0 0x1000000 stopwatch-backup.bin
python -m esptool --chip esp32s3 --port PORT write_flash 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin
```
Do not erase all flash. Save the existing firmware/backup privately before flashing, particularly CaosWatch or other apps. Backups may contain private data. This overwrites the existing app and may change the partition table. A backup is not a guarantee of recovery on devices with security features enabled.

## Acceptance on physical watch
1. Boot: title, touch menu, no reset loop; serial reports display=466x466, buffers=1, nonzero PSRAM, imu=1.
2. TOUCH: tap / drag to move, automatic slash, kill particles and sound. Try near edge and center.
3. Survive first 30 seconds; pick one of three unique upgrades; next wave starts and effects change.
4. Survive to wave 5 and defeat boss; check boss HP bar.
5. Pause, switch to MOTION, resume holding the desired neutral position. Tilt in all four directions; verify no drift and correct axes. Pause and switch back.
6. Toggle sound, confirm no unexpected continuous audio; damage vibration stops. Die, return, restart; verify best score survives power cycle.
7. Inspect dirty tiles around disappearing and overlapping enemies, slash, text and edges. Check serial render_calls/s, avg_render_us, dirty_pixels/full_pixels, rects, heap and PSRAM during quiet and dense waves.
8. Play at least 15 minutes; check thermal comfort, power, resets and memory stability. Stop if the device becomes unusually hot.

The build and simulator tests are necessary but insufficient for hardware acceptance. Full graphic assets and recorded voice are not included in alpha.
