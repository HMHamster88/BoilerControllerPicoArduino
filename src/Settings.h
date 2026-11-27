#ifndef Settings_h
#define Settings_h

#include <stdint.h>
#include <EEPROM.h>
#include "DallasTemperature.h"

const int settingsAddress = 0;

struct Settings // 0x02
{
    uint16_t servoMinAngle;     // 0x04
    uint16_t servoMaxAngle;     // 0x06
    uint16_t servoStartAngle;   // 0x08
    float shutterCloseTemp;     // 0x0C
    DeviceAddress sensorIds[2]; // 0x10
};

void checkValidAngle(uint16_t &angle)
{
    if (angle > 180)
    {
        angle = 180;
    }
}

void checkValues(Settings &settings)
{
    checkValidAngle(settings.servoStartAngle);
    checkValidAngle(settings.servoMinAngle);
    checkValidAngle(settings.servoMaxAngle);
};

void loadSettings(Settings &settings)
{
    EEPROM.get(settingsAddress, settings);
    checkValues(settings);
}

void saveSettings(Settings &settings)
{
    checkValues(settings);
    EEPROM.put(settingsAddress, settings);
    EEPROM.commit();
}

#endif