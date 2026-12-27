#include "sensor_demo.h"
#include "sensor_filter.h"
#include "thermal_control.h"
#include "task.h"

static void ThermalControlTask(void *argument)
{
    (void)argument;
    ThermalControl *control = ThermalControl_Create();
    ThermalControl_SetStateIdle(control);
    SensorFilter *filterA = SensorFilter_Create(SENSOR_CHANNEL_A);
    SensorFilter *filterB = SensorFilter_Create(SENSOR_CHANNEL_B);
    SensorFilter_Reset(filterA);
    SensorFilter_Reset(filterB);
    SensorPair filtered = {0};

    TickType_t lastWake = xTaskGetTickCount();
    TickType_t lastFilter = lastWake;
    TickType_t lastControl = lastWake;
    TickType_t lastHeartbeat = lastWake;
    bool startedTest = false;

    for (;;) {
        const TickType_t now = xTaskGetTickCount();
        SensorPair raw;
        const bool hasReading = SensorDemo_latestPair(&raw);
        if (hasReading && !startedTest) {
            startedTest = true;
            ThermalControl_Dispatch(control, CONTROL_START_TEST, now);
        }

        if (hasReading && SensorDemo_due(now, &lastFilter, pdMS_TO_TICKS(FILTER_PERIOD_MS))) {
            filtered.a = SensorFilter_Update(filterA, raw.a);
            filtered.b = SensorFilter_Update(filterB, raw.b);
            SensorDemo_recordFilter(raw, filtered);
        }
        if (hasReading && SensorDemo_due(now, &lastControl, pdMS_TO_TICKS(CONTROL_PERIOD_MS))) {
            SensorDemo_recordControl(filtered);
        }
        if (SensorDemo_due(now, &lastHeartbeat, pdMS_TO_TICKS(HEARTBEAT_PERIOD_MS))) {
            SensorDemo_heartbeat(now);
        }

        if (startedTest) {
            ThermalControl_Dispatch(control, CONTROL_CHECK_TEST_TIME, now);
        }

        /* The task waits between releases. Each dispatch has already returned. */
        SensorDemo_waitForNextPass(&lastWake);
    }
}

int main(void)
{
    SensorDemo_start(ThermalControlTask);
    return 0;
}
