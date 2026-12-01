#ifndef ModbusRegisters_h
#define ModbusRegisters_h

#include <stddef.h>
#include <stdint.h>
#include "Settings.h"
#include "DallasTemperature.h"
#include "RegisterMap.h"

// Адреса регистров заданы в RegisterMap.h; здесь они проверяются
// static_assert'ами и печатаются при сборке.

struct HoldingRegisters
{
    uint16_t servoValue;
    Settings settings; // 0x02 (выравнивание из-за float)
};

const uint8_t numHoldingRegisters = sizeof(HoldingRegisters) / 2;

union HoldingRegistersUnion
{
    HoldingRegisters registers;
    uint16_t array[numHoldingRegisters];
};

const uint8_t dsMaxCount = 2;

typedef char Address[16];

const int boilerSensorRegIndex = 0;

struct InputRegisters
{
    float dsTemp[dsMaxCount];            // 0x00
    float termocoupleTemp;               // 0x04
    DeviceAddress sensorIds[dsMaxCount]; // 0x06
};

const uint8_t numInputRegisters = sizeof(InputRegisters) / 2;

union InputRegistersUnion
{
    InputRegisters registers;
    uint16_t array[numInputRegisters];
};

// ---------------------------------------------------------------------------
// Проверка карты на этапе компиляции.
// Если поменять состав структур, сборка упадёт с понятным сообщением.
// ---------------------------------------------------------------------------
#define SETTINGS_OFFSET(member) (offsetof(HoldingRegisters, settings) + offsetof(Settings, member))

static_assert(offsetof(HoldingRegisters, servoValue) == H_REG_SERVO_VALUE * 2, "map: servoValue");
static_assert(SETTINGS_OFFSET(servoMinAngle) == H_REG_SERVO_MIN_ANGLE * 2, "map: servoMinAngle");
static_assert(SETTINGS_OFFSET(servoMaxAngle) == H_REG_SERVO_MAX_ANGLE * 2, "map: servoMaxAngle");
static_assert(SETTINGS_OFFSET(servoStartAngle) == H_REG_SERVO_START_ANGLE * 2, "map: servoStartAngle");
static_assert(SETTINGS_OFFSET(shutterCloseTemp) == H_REG_SHUTTER_CLOSE_TEMP * 2, "map: shutterCloseTemp");
static_assert(SETTINGS_OFFSET(sensorIds[0]) == H_REG_SENSOR_ID_0 * 2, "map: sensorIds[0]");
static_assert(SETTINGS_OFFSET(sensorIds[1]) == H_REG_SENSOR_ID_1 * 2, "map: sensorIds[1]");
static_assert(sizeof(HoldingRegisters) == H_REG_COUNT * 2, "map: holding count");

static_assert(offsetof(InputRegisters, dsTemp) == I_REG_DS_TEMP_0 * 2, "map: dsTemp[0]");
static_assert(offsetof(InputRegisters, dsTemp) + sizeof(float) == I_REG_DS_TEMP_1 * 2, "map: dsTemp[1]");
static_assert(offsetof(InputRegisters, termocoupleTemp) == I_REG_THERMOCOUPLE * 2, "map: termocoupleTemp");
static_assert(offsetof(InputRegisters, sensorIds) == I_REG_SENSOR_ID_0 * 2, "map: sensorIds[0] (input)");
static_assert(offsetof(InputRegisters, sensorIds) + sizeof(DeviceAddress) == I_REG_SENSOR_ID_1 * 2, "map: sensorIds[1] (input)");
static_assert(sizeof(InputRegisters) == I_REG_COUNT * 2, "map: input count");

// ---------------------------------------------------------------------------
// Печать карты в лог сборки: #pragma message при компиляции этого заголовка.
// ---------------------------------------------------------------------------
#define REG_STRINGIFY_(x) #x
#define REG_STRINGIFY(x) REG_STRINGIFY_(x)
#define REG_PRINT(label, value) _Pragma(REG_STRINGIFY(message(label " = " REG_STRINGIFY(value))))

REG_PRINT("[Modbus] holding  servoValue", H_REG_SERVO_VALUE)
REG_PRINT("[Modbus] holding  servoMinAngle", H_REG_SERVO_MIN_ANGLE)
REG_PRINT("[Modbus] holding  servoMaxAngle", H_REG_SERVO_MAX_ANGLE)
REG_PRINT("[Modbus] holding  servoStartAngle", H_REG_SERVO_START_ANGLE)
REG_PRINT("[Modbus] holding  shutterCloseTemp", H_REG_SHUTTER_CLOSE_TEMP)
REG_PRINT("[Modbus] holding  sensorIds[0]", H_REG_SENSOR_ID_0)
REG_PRINT("[Modbus] holding  sensorIds[1]", H_REG_SENSOR_ID_1)
REG_PRINT("[Modbus] holding  count", H_REG_COUNT)

REG_PRINT("[Modbus] input    dsTemp[0]", I_REG_DS_TEMP_0)
REG_PRINT("[Modbus] input    dsTemp[1]", I_REG_DS_TEMP_1)
REG_PRINT("[Modbus] input    termocoupleTemp", I_REG_THERMOCOUPLE)
REG_PRINT("[Modbus] input    sensorIds[0]", I_REG_SENSOR_ID_0)
REG_PRINT("[Modbus] input    sensorIds[1]", I_REG_SENSOR_ID_1)
REG_PRINT("[Modbus] input    count", I_REG_COUNT)

#endif
