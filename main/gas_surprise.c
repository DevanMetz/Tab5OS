#include "gas_surprise.h"
#include <math.h>
#include <string.h>

void gas_surprise_reset(gas_surprise_t *state)
{
    memset(state, 0, sizeof(*state));
}

bool gas_surprise_update(gas_surprise_t *state, float ohms)
{
    if (!isfinite(ohms) || ohms <= 0) return false;
    if (state->calibration_samples < GAS_SURPRISE_CALIBRATION_SAMPLES) {
        state->calibration_samples++;
        state->baseline += (ohms - state->baseline) / state->calibration_samples;
        return true;
    }
    if (state->triggered) {
        if (ohms >= state->baseline * 0.85f) {
            state->triggered = false;
            state->low_samples = 0;
        }
    } else if (ohms < state->baseline * 0.70f) {
        if (++state->low_samples >= 2) state->triggered = true;
    } else {
        state->low_samples = 0;
        /* Follow slow ambient drift, but do not learn away a large drop. */
        if (ohms >= state->baseline * 0.85f)
            state->baseline += (ohms - state->baseline) * 0.01f;
    }
    return true;
}
