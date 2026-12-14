#include <assert.h>
#include <math.h>
#include "gas_surprise.h"

int main(void)
{
    gas_surprise_t s;
    gas_surprise_reset(&s);
    assert(!gas_surprise_update(&s, NAN));
    assert(!gas_surprise_update(&s, 0));
    assert(s.calibration_samples == 0);
    for (unsigned i = 0; i < GAS_SURPRISE_CALIBRATION_SAMPLES; i++)
        assert(gas_surprise_update(&s, 100000));
    assert(!s.triggered && s.baseline == 100000);
    gas_surprise_update(&s, 60000);
    assert(!s.triggered);
    gas_surprise_update(&s, 90000);
    float baseline_before_event = s.baseline;
    gas_surprise_update(&s, 60000);
    assert(!s.triggered);
    gas_surprise_update(&s, 60000);
    assert(s.triggered);
    gas_surprise_update(&s, 80000);
    assert(s.triggered && s.baseline == baseline_before_event);
    gas_surprise_update(&s, 86000);
    assert(!s.triggered);
    gas_surprise_reset(&s);
    assert(!s.triggered && s.calibration_samples == 0 && s.baseline == 0);
    return 0;
}
