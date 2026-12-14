/* Real LVGL timer, BME688 app and Bosch driver. Model just the bus and clock. */
#include "bme688_tool.h"
#include "bme68x_vendor/bme68x.h"
#include "esp_timer.h"
#include "freertos/task.h"
#include "i2c_register.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); exit(1); \
} } while (0)

typedef struct {
    uint8_t regs[256];
    unsigned writes, resets;
} device_t;

static device_t high, low;
static bool stuck, fail_reset, fail_sample;
static uint8_t gas_flags = BME68X_GASM_VALID_MSK | BME68X_HEAT_STAB_MSK;
static uint8_t gas_range = 9;
static int64_t now_us, tick_start, reset_us;
static unsigned transfers, mode_reads, stops;
static lv_obj_t *content;

int64_t esp_timer_get_time(void)
{
    return now_us;
}

void vTaskDelay(TickType_t ticks)
{
    const int64_t period = 1000000 / configTICK_RATE_HZ;
    CHECK(ticks > 0);
    now_us = (now_us / period + ticks) * period;
    CHECK(now_us - tick_start < 125000);
}

static device_t *transfer(uint8_t addr, uint32_t speed)
{
    CHECK(addr == 0x77 || addr == 0x76);
    CHECK(speed == 100000 && now_us - tick_start < 100000);
    transfers++;
    return addr == 0x77 ? &high : &low;
}

esp_err_t i2c_register_read(uint8_t addr, uint8_t reg, uint32_t speed, uint8_t *data, size_t len)
{
    device_t *dev = transfer(addr, speed);
    CHECK(len && len <= I2C_REGISTER_MAX_BYTES && reg + len <= sizeof(dev->regs));
    if (reset_us) {
        CHECK(now_us - reset_us >= BME68X_PERIOD_RESET);
        reset_us = 0;
    }
    memcpy(data, dev->regs + reg, len);
    if (reg == BME68X_REG_CTRL_MEAS && stuck) {
        CHECK(++mode_reads < 20); /* Also fail fast if polling stops advancing time. */
        data[0] = BME68X_FORCED_MODE;
    }
    if (reg == BME68X_REG_FIELD0) {
        CHECK(len == BME68X_LEN_FIELD);
        dev->regs[BME68X_REG_CTRL_MEAS] &= ~BME68X_MODE_MSK;
        if (fail_sample) return ESP_FAIL;
        data[0] = BME68X_NEW_DATA_MSK;
        data[15] = 128; /* Gas ADC 512. Ranges 9 and 10 yield 125 and 62.5 kOhm. */
        data[16] = gas_flags | gas_range;
    }
    return ESP_OK;
}

esp_err_t i2c_register_write_byte(uint8_t addr, uint8_t reg, uint32_t speed, uint8_t value)
{
    device_t *dev = transfer(addr, speed);
    CHECK(dev->regs[BME68X_REG_CHIP_ID] == BME68X_CHIP_ID);
    CHECK(dev->regs[BME68X_REG_VARIANT_ID] == BME68X_VARIANT_GAS_HIGH);
    dev->writes++;
    if (reg == BME68X_REG_SOFT_RESET) {
        CHECK(value == BME68X_SOFT_RESET_CMD);
        if (fail_reset) return ESP_FAIL;
        dev->resets++;
        reset_us = now_us;
    }
    dev->regs[reg] = value;
    return ESP_OK;
}

esp_err_t i2c_register_stop(void)
{
    stops++;
    return ESP_OK;
}

static void advance(unsigned seconds)
{
    while (seconds--) {
        /* Begin one microsecond before the next 100 Hz scheduler tick. */
        tick_start = now_us = (now_us / 1000000 + 1) * 1000000 + 9999;
        lv_tick_inc(1000);
        lv_timer_handler();
    }
}

static lv_obj_t *find_text(lv_obj_t *obj, const char *part)
{
    if (lv_obj_check_type(obj, &lv_label_class) && strstr(lv_label_get_text(obj), part)) return obj;
    for (uint32_t i = 0; i < lv_obj_get_child_count(obj); ++i) {
        lv_obj_t *label = find_text(lv_obj_get_child(obj, i), part);
        if (label) return label;
    }
    return NULL;
}

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    (void)area;
    (void)pixels;
    lv_display_flush_ready(display);
}

int main(void)
{
    static uint16_t pixels[720 * 1280];
    lv_init();
    lv_display_t *display = lv_display_create(720, 1280);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, pixels, NULL, sizeof(pixels), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display, flush);
    content = lv_obj_create(lv_screen_active());
    lv_obj_set_size(content, 720, 1180);

    high.regs[BME68X_REG_CHIP_ID] = 0x60; /* BME280 */
    low.regs[BME68X_REG_CHIP_ID] = BME68X_CHIP_ID;
    low.regs[BME68X_REG_VARIANT_ID] = BME68X_VARIANT_GAS_LOW; /* BME680 */
    bme688_tool_show(content);
    advance(3);
    CHECK(!high.writes && !low.writes && find_text(content, "Retrying"));

    low.regs[BME68X_REG_VARIANT_ID] = BME68X_VARIANT_GAS_HIGH;
    fail_reset = true;
    advance(1);
    CHECK(low.writes == 1 && find_text(content, "Retrying"));
    fail_reset = false;
    advance(58);
    CHECK(low.resets == 1 && !high.writes && !reset_us);
    CHECK(find_text(content, "Connected at 0x76") && find_text(content, "29/30"));
    gas_flags = BME68X_GASM_VALID_MSK; /* Heater not stable. */
    advance(2);
    CHECK(find_text(content, "29/30") && find_text(content, "warming up"));
    gas_flags |= BME68X_HEAT_STAB_MSK;
    advance(2);
    CHECK(find_text(content, "watching"));

    gas_range = 10;
    advance(4);
    CHECK(find_text(content, "FART ALERT") && find_text(content, "-50%"));
    gas_flags = BME68X_HEAT_STAB_MSK; /* No valid gas conversion. */
    advance(2);
    CHECK(find_text(content, "last valid reading") && !find_text(content, "-50%"));
    gas_flags |= BME68X_GASM_VALID_MSK;
    advance(2);
    CHECK(find_text(content, "FART ALERT") && find_text(content, "-50%"));
    fail_sample = true;
    advance(2);
    CHECK(find_text(content, "read failed"));
    fail_sample = false;
    advance(2);
    CHECK(find_text(content, "FART ALERT") && find_text(content, "-50%"));

    /* A device that ACKs every sleep request but never sleeps must yield
     * to LVGL both at conversion start and during the subsequent setup. */
    stuck = true;
    advance(1);
    CHECK(mode_reads > 1 && find_text(content, "Reconnecting"));
    mode_reads = 0;
    advance(1);
    CHECK(mode_reads > 1 && find_text(content, "Retrying"));
    stuck = false;
    gas_range = 9;
    advance(2);
    CHECK(find_text(content, "watching") && !find_text(content, "FART ALERT"));

    low.regs[BME68X_REG_CHIP_ID] = 0x60;
    high.regs[BME68X_REG_CHIP_ID] = BME68X_CHIP_ID;
    high.regs[BME68X_REG_VARIANT_ID] = BME68X_VARIANT_GAS_HIGH;
    advance(3);
    CHECK(high.resets == 1 && find_text(content, "Connected at 0x77") && find_text(content, "1/30"));
    lv_obj_t *reset = find_text(content, "RECALIBRATE");
    CHECK(reset && lv_obj_send_event(lv_obj_get_parent(reset), LV_EVENT_CLICKED, NULL) == LV_RESULT_OK);
    CHECK(find_text(content, "0/30"));

    advance(1); /* Leave with an outstanding measurement. */
    bme688_tool_stop();
    lv_obj_clean(content);
    unsigned before = transfers;
    advance(3);
    CHECK(stops == 1 && transfers == before);
    lv_deinit();
    puts("BME688: identity, reset timing, calibration, alerts, bounded polling, reconnect and Home PASS");
    return 0;
}
