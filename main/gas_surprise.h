#pragma once
#include <stdbool.h>

typedef struct {
    float baseline;
    unsigned calibration_samples;
    unsigned low_samples;
    bool triggered;
} gas_surprise_t;

void gas_surprise_reset(gas_surprise_t *state);
/* Returns false for invalid readings; they do not change the state. */
bool gas_surprise_update(gas_surprise_t *state, float ohms);

#define GAS_SURPRISE_CALIBRATION_SAMPLES 30U
