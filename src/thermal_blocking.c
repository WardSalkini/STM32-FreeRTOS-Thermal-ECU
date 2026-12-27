#include "sensor_demo.h"
#include "task.h"

/* The deliberate state bug: both sensor channels update the same history. */
static int32_t filterHistory = 0;

static int32_t FilterUpdate(int32_t sample)
{
    filterHistory = (filterHistory + sample) / 2;
    return filterHistory;
}

static void RunBlockingLedTest(void)
{
    SensorDemo_setTestLed(true);
    /* This also pauses the filter, threshold and heartbeat work in this task. */
    vTaskDelay(pdMS_TO_TICKS(TEST_DURATION_MS));
    SensorDemo_setTestLed(false);
}

static void ThermalControlTask(void *argument)
{
    (void)argument;
    TickType_t lastWake = xTaskGetTickCount();
    TickType_t lastFilter = lastWake;
    TickType_t lastControl = lastWake;
    TickType_t lastHeartbeat = lastWake;
    bool startedTest = false;
    SensorPair filtered = {0};

    for (;;) {
        TickType_t now = xTaskGetTickCount();
        SensorPair sensor_pair;
        const bool hasReading = SensorDemo_latestPair(&sensor_pair);
        if (hasReading && !startedTest) {
            startedTest = true;
            RunBlockingLedTest();
            /* Use the pair that started the test for the first filter result. */
            now = xTaskGetTickCount();
        }

        if (hasReading && SensorDemo_due(now, &lastFilter, pdMS_TO_TICKS(FILTER_PERIOD_MS))) {
            filtered.a = FilterUpdate(sensor_pair.a);
            filtered.b = FilterUpdate(sensor_pair.b);
            SensorDemo_recordFilter(sensor_pair, filtered);
        }
        if (hasReading && SensorDemo_due(now, &lastControl, pdMS_TO_TICKS(CONTROL_PERIOD_MS))) {
            SensorDemo_recordControl(filtered);
        }
        if (SensorDemo_due(now, &lastHeartbeat, pdMS_TO_TICKS(HEARTBEAT_PERIOD_MS))) {
            SensorDemo_heartbeat(now);
        }

        SensorDemo_waitForNextPass(&lastWake);
    }
}

int main(void)
{
    SensorDemo_start(ThermalControlTask);
    return 0;
}
