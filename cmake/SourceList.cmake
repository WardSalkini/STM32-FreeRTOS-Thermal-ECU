# Scan application, driver, board and utility sources. This avoids scanning
# vendor code or compiler-generated C files in build directories.
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
        "${PROJECT_PATH}/src/*.c"
        "${PROJECT_PATH}/src/*.s"
        "${PROJECT_PATH}/src/*.S"
        "${PROJECT_PATH}/Drivers/*.c"
        "${PROJECT_PATH}/BSP/*.c"
        "${PROJECT_PATH}/Lib/*.c"
)

set(DEMO_VARIANT "scheduler" CACHE STRING "Firmware example to build")
set_property(CACHE DEMO_VARIANT PROPERTY STRINGS scheduler blocking state_machine thermal)
option(ALARM_IMPL_BLOCKING "thermal: build the OLD blocking alarm (for before/after gaps)" OFF)
option(THERMAL_STRESS_TASK "thermal: add the CPU stress injector task" OFF)

# Each example provides its own entry point. Select only its supporting code.
set(scheduler_source "${PROJECT_PATH}/src/main.c")
set(blocking_source "${PROJECT_PATH}/src/thermal_blocking.c")
set(state_machine_source "${PROJECT_PATH}/src/thermal_state_machine.c")
set(sensor_demo_source "${PROJECT_PATH}/runtime/sensor_demo.c")
set(thermal_components
        "${PROJECT_PATH}/Lib/sensor_filter.c"
        "${PROJECT_PATH}/Lib/thermal_control.c")
list(REMOVE_ITEM SRC_FILES
        "${scheduler_source}" "${blocking_source}" "${state_machine_source}"
        ${thermal_components})

if(DEMO_VARIANT STREQUAL "scheduler")
    list(APPEND SRC_FILES "${scheduler_source}")
elseif(DEMO_VARIANT STREQUAL "blocking")
    list(APPEND SRC_FILES "${blocking_source}" "${sensor_demo_source}")
elseif(DEMO_VARIANT STREQUAL "state_machine")
    list(APPEND SRC_FILES "${state_machine_source}" "${sensor_demo_source}" ${thermal_components})
elseif(DEMO_VARIANT STREQUAL "thermal")
    # Task 3 Thermal ECU: pure components + RTOS application. Nothing from
    # src/ or runtime/ is built (each of those has its own main()).
    file(GLOB THERMAL_SOURCES CONFIGURE_DEPENDS
            "${PROJECT_PATH}/thermal/comp/*.c"
            "${PROJECT_PATH}/thermal/app/*.c")
    list(APPEND SRC_FILES ${THERMAL_SOURCES})
    list(APPEND COMPILER_DEFINE THERMAL_APP)
    if(ALARM_IMPL_BLOCKING)
        list(APPEND COMPILER_DEFINE ALARM_IMPL_BLOCKING=1)
    endif()
    if(THERMAL_STRESS_TASK)
        list(APPEND COMPILER_DEFINE THERMAL_STRESS_TASK=1)
    endif()
else()
    message(FATAL_ERROR "DEMO_VARIANT must be scheduler, blocking, state_machine or thermal")
endif()

if(USE_HAL)
    # Keep the enabled HAL modules consistent with stm32f1xx_hal_conf.h.
    set(HAL_SOURCE_DIR "${PROJECT_PATH}/STM32-base-STM32Cube/HAL/${SERIES_FOLDER}/src")
    set(SRC_FILES ${SRC_FILES}
            "${HAL_SOURCE_DIR}/stm32f1xx_hal.c"
            "${HAL_SOURCE_DIR}/stm32f1xx_hal_cortex.c"
            "${HAL_SOURCE_DIR}/stm32f1xx_hal_gpio.c"
            "${HAL_SOURCE_DIR}/stm32f1xx_hal_rcc.c"
            "${HAL_SOURCE_DIR}/stm32f1xx_hal_rcc_ex.c"
            "${HAL_SOURCE_DIR}/stm32f1xx_hal_flash.c"
            "${HAL_SOURCE_DIR}/stm32f1xx_hal_flash_ex.c"
    )
endif ()

set(SOURCE_LIST ${SOURCE_LIST} ${SRC_FILES}
        "${PROJECT_PATH}/STM32-base-STM32Cube/CMSIS/${SERIES_FOLDER}/src/system_stm32f1xx.c")
