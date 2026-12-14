# Third-party notices

Tab5 OS is licensed under Apache License 2.0. The release `LICENSE` file contains that license text. The firmware also links the following pinned projects; exact registry hashes and transitive relationships are recorded in the released `dependencies.lock`.

| Project | Version | License |
| --- | ---: | --- |
| ESP-IDF | 5.4.2 | Apache-2.0, with bundled third-party components identified by ESP-IDF's SPDX/SBOM metadata |
| LVGL | 9.5.0 | MIT; see `LVGL_LICENSE.txt` and `LVGL_COPYRIGHTS.md` in the release |
| espressif/cmake_utilities | 0.5.3 | Apache-2.0 |
| espressif/eppp_link | 1.1.5 | Apache-2.0 |
| espressif/esp_codec_dev | 1.3.4 | Apache-2.0 |
| espressif/esp_hosted | 1.4.0 | Apache-2.0 |
| espressif/esp_lcd_ili9881c | 1.0.1 | Apache-2.0 |
| espressif/esp_lcd_st7703 | 1.0.3 | Apache-2.0 |
| espressif/esp_lcd_touch | 1.1.2 | Apache-2.0 |
| espressif/esp_lcd_touch_gt911 | 1.1.3 | Apache-2.0 |
| espressif/esp_lcd_touch_st7123 | 1.0.0 | Apache-2.0 |
| espressif/esp_lvgl_port | 2.5.0 | Apache-2.0 |
| espressif/esp_serial_slave_link | 1.1.2 | Apache-2.0 |
| espressif/esp_wifi_remote | 0.8.5 | Apache-2.0 |
| espressif/mdns | 1.11.3 | Apache-2.0 |
| espressif/usb_host_hid | 1.0.3 | Apache-2.0 |
| M5Stack Tab5 BSP-derived components | repository revision | Apache-2.0 |
| Espressif ST7121 panel driver | repository revision | Apache-2.0 |
| Bosch BME68x Sensor API | v4.4.8, revision 80ea120a8b8ac987d7d79eb68a9ed796736be845 | BSD-3-Clause; see `main/bme68x_vendor/LICENSE` |

LVGL's own copyright inventory identifies optional and bundled libraries under additional permissive licenses. The release includes that upstream inventory unchanged. Only libraries enabled by the compiled configuration are linked into the firmware.

Source and license locations:

- ESP-IDF: <https://github.com/espressif/esp-idf>
- Espressif Component Registry: <https://components.espressif.com/>
- LVGL: <https://github.com/lvgl/lvgl>
- M5Stack Tab5 user demo/BSP source: <https://github.com/m5stack/M5Tab5-UserDemo>
- Bosch BME68x Sensor API: <https://github.com/boschsensortec/BME68x_SensorAPI>

The upstream M5Tab5-UserDemo repository has an MIT root license. Its `platforms/tab5/components/m5stack_tab5/` component has its own Apache-2.0 license and file headers; the vendored component retains that license in `components/m5stack_tab5/LICENSE`.

This notice is informational and does not replace any license text shipped with the corresponding source or release.

## Bosch BME68x Sensor API license

Copyright (c) 2023 Bosch Sensortec GmbH. All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
