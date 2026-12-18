# Third-party libraries / 外部ライブラリ

The pinned vgmM5 synthesis and MDX/PDX source files are included in this repository for reproducibility. PlatformIO downloads the external framework and M5 libraries defined by `platformio.ini`. Each component remains subject to its original license.

| Library | License | Upstream |
| --- | --- | --- |
| ESP8266Audio 1.9.7 | GPL-3.0-or-later | https://github.com/earlephilhower/ESP8266Audio |
| M5Unified 0.2.25 | MIT | https://github.com/m5stack/M5Unified |
| M5GFX 0.2.33 | MIT | https://github.com/m5stack/M5GFX |
| M5PM1 | MIT | https://github.com/m5stack/M5PM1 |
| M5IOE1 | MIT | https://github.com/m5stack/M5IOE1 |
| Arduino-ESP32 / ESP-IDF components | See upstream notices | https://github.com/espressif/arduino-esp32 |

The GPL-3.0-or-later license in this repository covers the VinylM5 source code. Third-party notices and license requirements are not replaced by the project license. Cover artwork (`vin.gif`) is not included in the source-code license and remains subject to its creator's rights.

外部ライブラリは各配布元のライセンスに従います。`vin.gif` はソースコードのGPLライセンス対象外です。

## Pinned source components

| Component | Source and license notes | Upstream |
| --- | --- | --- |
| vgmM5lib FM/PSG/PCM synthesis cores | Pinned commit `a0a0f974dec0a6f673646512f2eafa2b5e51e602`; consult upstream original notices (mixed origins) | https://github.com/Layer812/vgmM5 |
| vgmM5 MDX/PDX driver (`src/mdx_core/`) | Same pinned commit; consult upstream source copyright and notices | https://github.com/Layer812/vgmM5 |
| `vgz_puff.cpp` (Mark Adler puff) | zlib license as found in the original source | https://github.com/Layer812/vgmM5/blob/main/cardputer/src/puff.cpp |

Third-party source notices must be preserved. No musical recordings, copyrighted game assets or ROMs from user-submitted examples are bundled with the source. The small generated SN76489 demonstration is part of the development fixtures.
