#ifndef ModbusRegisters_h
#define ModbusRegisters_h

#include <stdint.h>
#include "Settings.h"
#include "DallasTemperature.h"

struct HoldingRegisters
{
    uint16_t servoValue;
    Settings settings; // 0x02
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

#endif