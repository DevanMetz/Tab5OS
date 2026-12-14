#include "bme688_tool.h"

#include <stdio.h>
#include <string.h>
#include "bme68x_vendor/bme68x.h"
#include "i2c_register.h"
#include "gas_surprise.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define SENSOR_SPEED_HZ 100000U
/* One budget for the whole LVGL callback, including both probe addresses.
 * A transfer already in progress has its own 50 ms I2C timeout. */
#define SENSOR_IO_BUDGET_US 100000

typedef struct {
    int64_t deadline_us;
    uint8_t address;
    bool write_failed;
} sensor_bus_t;

static sensor_bus_t bus;
static struct bme68x_dev sensor;
static lv_timer_t *timer;
static lv_obj_t *status_label, *readings_label, *gas_label, *detector_label;
static bool ready, measuring;
static gas_surprise_t detector;
static uint8_t detector_address;

static void show_calibration(void)
{
    lv_label_set_text_fmt(detector_label, "Calibrating in normal air: %u/%u",
                          detector.calibration_samples, GAS_SURPRISE_CALIBRATION_SAMPLES);
}

static void reset_detector(lv_event_t *event)
{
    (void)event;
    gas_surprise_reset(&detector);
    show_calibration();
}

static void detector_waiting(void)
{
    if (detector.triggered)
        lv_label_set_text(detector_label, "FART ALERT! Maybe... (last valid reading)");
    else if (detector.calibration_samples && detector.calibration_samples < GAS_SURPRISE_CALIBRATION_SAMPLES)
        show_calibration();
    else
        lv_label_set_text(detector_label, "Detector waiting for valid gas readings.");
}

static void reconnect(const char *message)
{
    ready = measuring = false;
    lv_label_set_text(status_label, message);
    lv_label_set_text(readings_label, "Waiting for sensor...");
    lv_label_set_text(gas_label, "");
    detector_waiting();
}

static BME68X_INTF_RET_TYPE sensor_read(uint8_t reg, uint8_t *data, uint32_t len, void *ctx)
{
    sensor_bus_t *io = ctx;
    /* Bosch polls CTRL_MEAS until sleep, including during configuration.
     * Returning an interface error here terminates that loop. */
    if (io->write_failed || esp_timer_get_time() >= io->deadline_us) {
        memset(data, 0, len);
        return -1;
    }
    return i2c_register_read(io->address, reg, SENSOR_SPEED_HZ, data, len) == ESP_OK ? 0 : -1;
}

/* Bosch supplies interleaved register/value pairs after the first address. */
static BME68X_INTF_RET_TYPE sensor_write(uint8_t reg, const uint8_t *data, uint32_t len, void *ctx)
{
    sensor_bus_t *io = ctx;
    if (!len || !(len & 1)) return -1;
    for (uint32_t i = 0; i < len; i += 2) {
        if (i) reg = data[i - 1];
        if (esp_timer_get_time() >= io->deadline_us ||
            i2c_register_write_byte(io->address, reg, SENSOR_SPEED_HZ, data[i]) != ESP_OK) {
            /* bme68x_init ignores the reset result. Fail its next read too. */
            io->write_failed = true;
            return -1;
        }
    }
    return 0;
}

static void sensor_delay(uint32_t us, void *ctx)
{
    (void)ctx;
    /* The first tick can arrive immediately. Measure the elapsed time. */
    int64_t resume_us = esp_timer_get_time() + us;
    while (esp_timer_get_time() < resume_us) vTaskDelay(1);
}

static bool is_bme688(void)
{
    /* bme68x_init writes a reset before it checks the chip ID. The BME680
     * shares that ID, so also check the BME688 variant before any write. */
    uint8_t id;
    return bme68x_get_regs(BME68X_REG_CHIP_ID, &id, 1, &sensor) == BME68X_OK &&
           id == BME68X_CHIP_ID &&
           bme68x_get_regs(BME68X_REG_VARIANT_ID, &id, 1, &sensor) == BME68X_OK &&
           id == BME68X_VARIANT_GAS_HIGH;
}

static bool connect_sensor(void)
{
    static const uint8_t addresses[] = {BME68X_I2C_ADDR_HIGH, BME68X_I2C_ADDR_LOW};
    for (unsigned i = 0; i < sizeof(addresses); i++) {
        bus.address = addresses[i];
        bus.write_failed = false;
        memset(&sensor, 0, sizeof(sensor));
        sensor.intf = BME68X_I2C_INTF;
        sensor.intf_ptr = &bus;
        sensor.read = sensor_read;
        sensor.write = sensor_write;
        sensor.delay_us = sensor_delay;
        sensor.amb_temp = 25;
        if (!is_bme688() || bme68x_init(&sensor) != BME68X_OK ||
            sensor.variant_id != BME68X_VARIANT_GAS_HIGH) continue;
        struct bme68x_conf conf = { .filter = BME68X_FILTER_OFF, .odr = BME68X_ODR_NONE,
            .os_hum = BME68X_OS_16X, .os_pres = BME68X_OS_1X, .os_temp = BME68X_OS_2X };
        struct bme68x_heatr_conf heater = { .enable = BME68X_ENABLE, .heatr_temp = 300, .heatr_dur = 100 };
        if (bme68x_set_conf(&conf, &sensor) == BME68X_OK &&
            bme68x_set_heatr_conf(BME68X_FORCED_MODE, &heater, &sensor) == BME68X_OK) return true;
    }
    return false;
}

static void tick(lv_timer_t *unused)
{
    (void)unused;
    bus.deadline_us = esp_timer_get_time() + SENSOR_IO_BUDGET_US;
    if (!ready) {
        ready = connect_sensor();
        if (!ready) {
            reconnect("BME688 unavailable. Check 3.3 V power and wiring. Retrying...");
            return;
        }
        if (detector_address != bus.address) {
            gas_surprise_reset(&detector);
            detector_address = bus.address;
        }
    } else if (!measuring && !is_bme688()) {
        /* The external bus is released between samples. */
        reconnect("Sensor changed or disconnected. Reconnecting...");
        return;
    }
    if (!measuring) {
        if (bme68x_set_op_mode(BME68X_FORCED_MODE, &sensor) != BME68X_OK) {
            reconnect("Sensor communication lost. Reconnecting...");
            return;
        }
        measuring = true;
        return;
    }
    measuring = false;
    struct bme68x_data data = {0};
    uint8_t count = 0;
    if (bme68x_get_data(BME68X_FORCED_MODE, &data, &count, &sensor) != BME68X_OK || !count) {
        reconnect("Sensor read failed. Reconnecting...");
        return;
    }
    char text[256];
    snprintf(text, sizeof(text), "Connected at 0x%02X  |  Updates about every 2 seconds", bus.address);
    lv_label_set_text(status_label, text);
    snprintf(text, sizeof(text), "Temperature    %.1f C  /  %.1f F\n\nHumidity          %.1f %% RH\n\nPressure           %.1f hPa",
             (double)data.temperature, (double)(data.temperature * 1.8f + 32),
             (double)data.humidity, (double)(data.pressure / 100.0f));
    lv_label_set_text(readings_label, text);
    const uint8_t valid = BME68X_GASM_VALID_MSK | BME68X_HEAT_STAB_MSK;
    if ((data.status & valid) != valid || !gas_surprise_update(&detector, data.gas_resistance)) {
        lv_label_set_text(gas_label, "Gas resistance    warming up / unavailable");
        detector_waiting();
        return;
    }
    snprintf(text, sizeof(text), "Gas resistance    %.1f kOhm", (double)(data.gas_resistance / 1000.0f));
    lv_label_set_text(gas_label, text);
    if (detector.calibration_samples < GAS_SURPRISE_CALIBRATION_SAMPLES) {
        show_calibration();
        return;
    }
    float change = (data.gas_resistance / detector.baseline - 1.0f) * 100.0f;
    snprintf(text, sizeof(text), "%s\nGas resistance change: %+.0f%% from baseline",
             detector.triggered ? "FART ALERT! Maybe..." : "Fart detector: watching", (double)change);
    lv_label_set_text(detector_label, text);
}

void bme688_tool_show(lv_obj_t *parent)
{
    ready = measuring = false;
    detector_address = 0;
    gas_surprise_reset(&detector);
    lv_obj_t *column = lv_obj_create(parent);
    lv_obj_remove_style_all(column);
    lv_obj_set_size(column, 640, LV_SIZE_CONTENT);
    lv_obj_remove_flag(column, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(column, 14, 0);
    lv_obj_set_style_text_font(column, &lv_font_montserrat_28, 0);
    lv_obj_t *title = lv_label_create(column);
    lv_label_set_text(title, "BME688 Environment");
    status_label = lv_label_create(column);
    lv_obj_set_width(status_label, 630);
    lv_label_set_long_mode(status_label, LV_LABEL_LONG_WRAP);
    lv_label_set_text(status_label, "Connecting...");
    readings_label = lv_label_create(column);
    lv_label_set_text(readings_label, "Waiting for sensor...");
    gas_label = lv_label_create(column);
    lv_label_set_text(gas_label, "");
    detector_label = lv_label_create(column);
    lv_obj_set_width(detector_label, 630);
    lv_label_set_long_mode(detector_label, LV_LABEL_LONG_WRAP);
    lv_label_set_text(detector_label, "Detector waiting for valid gas readings.");
    lv_obj_t *reset = lv_button_create(column);
    lv_obj_add_event_cb(reset, reset_detector, LV_EVENT_CLICKED, NULL);
    lv_obj_t *reset_text = lv_label_create(reset);
    lv_label_set_text(reset_text, "RECALIBRATE");
    lv_obj_center(reset_text);
    lv_obj_t *note = lv_label_create(column);
    lv_obj_set_width(note, 630);
    lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
    lv_label_set_text(note, "For fun: perfumes, food, humidity and other changes can trigger this too. It cannot identify a fart or measure a specific gas.");
    timer = lv_timer_create(tick, 1000, NULL);
    if (!timer) lv_label_set_text(status_label, "Unable to start sensor timer. Reopen the app.");
}

void bme688_tool_stop(void)
{
    if (timer) { lv_timer_delete(timer); timer = NULL; }
    ready = measuring = false;
    i2c_register_stop();
    status_label = readings_label = gas_label = detector_label = NULL;
}
