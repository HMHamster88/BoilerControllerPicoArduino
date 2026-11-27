#include <Arduino.h>

#include <ModbusADU.h>
#include <ModbusSlaveLogic.h>
#include <ModbusRTUComm.h>
#include <max6675.h>
#include <NonBlockingDallas.h>
#include <GyverButton.h>

#include "Servo.h"
#include "ModbusRegisters.h"

const unsigned long tempUpdateInterval = 5000;
// GP0 - TX
// GP1 - RX
#define MODBUS_SERIAL Serial1
// One Wire for DS
const int ONE_WIRE_BUS = 3;
// Servo signal pin
const int SHUTTER_SERVO_PIN = 2;
// Max spi
const int SO_PIN = 8;   // Serail Out (SO) pin
const int CS_PIN = 9;   // Chip Select (CS) pin
const int SCK_PIN = 10; // Clock (SCK) pin
// Buttons
const int BUTTON_1_PIN = 12;
const int BUTTON_2_PIN = 13;

#define MODBUS_BAUD 38400
#define MODBUS_CONFIG SERIAL_8N1
#define MODBUS_UNIT_ID 1

const uint16_t shutterButtonMoveStep = 20;

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature dallasTemp(&oneWire);
NonBlockingDallas temperatureSensors(&dallasTemp);

ModbusRTUComm rtuComm(MODBUS_SERIAL);
ModbusSlaveLogic modbusLogic;

InputRegistersUnion inputRegisters;
HoldingRegistersUnion holdingRegisters;

Servo shutterServo(SHUTTER_SERVO_PIN);

MAX6675 thermocouple(SCK_PIN, CS_PIN, SO_PIN);

GButton button1(BUTTON_1_PIN);
GButton button2(BUTTON_2_PIN);

unsigned long ledOnTime = 0;
void turnOffLed(unsigned long timeMs)
{
  unsigned long now = millis();
  digitalWrite(LED_BUILTIN, LOW);
  ledOnTime = now + timeMs;
}

int getDsInputRegIndexByAddress(DeviceAddress address)
{
  for (int i = 0; i < dsMaxCount; i++)
  {
    if (memcmp(address, holdingRegisters.registers.settings.sensorIds[i], sizeof(DeviceAddress)) == 0)
    {
      return i;
    }
  }
  return -1;
}

void handleTemperatureChange(int deviceIndex, int32_t temperatureRAW)
{
  DeviceAddress address;
  temperatureSensors.getDeviceAddress(deviceIndex, address);

  int regIndex = getDsInputRegIndexByAddress(address);
  if (regIndex >= 0)
  {
    if (temperatureRAW == DEVICE_POWER_ON_RESET_RAW)
    {
      inputRegisters.registers.dsTemp[regIndex] = NAN;
    }
    else
    {
      float temp = temperatureSensors.rawToCelsius(temperatureRAW);
      inputRegisters.registers.dsTemp[regIndex] = temperatureSensors.rawToCelsius(temperatureRAW);
      if (regIndex == boilerSensorRegIndex)
      {
        if (temp > holdingRegisters.registers.settings.shutterCloseTemp)
        {
          holdingRegisters.registers.servoValue = 0;
          Serial.println(holdingRegisters.registers.settings.shutterCloseTemp);
          Serial.println("Close shutter on temperature");
        }
      }
    }
  }
}

void deviceDisconnected(int deviceIndex)
{
  DeviceAddress address;
  temperatureSensors.getDeviceAddress(deviceIndex, address);
  int regIndex = getDsInputRegIndexByAddress(address);
  if (regIndex >= 0)
  {
    inputRegisters.registers.dsTemp[regIndex] = NAN;
    if (regIndex == boilerSensorRegIndex)
    {
      holdingRegisters.registers.servoValue = 0;
      Serial.println("Close shutter on device disconnect");
    }
  }
}

int servoValuToAngle(uint16_t value, uint16_t minAngle, uint16_t maxAngle)
{
  if (value > 100)
  {
    value = 100;
  }
  if (maxAngle > minAngle)
  {
    return (value * (maxAngle - minAngle)) / 100 + minAngle;
  }
  else
  {
    return ((100 - value) * (minAngle - maxAngle)) / 100 + maxAngle;
  }
}

void moveServo()
{
  if (shutterServo.setAngle(servoValuToAngle(
          holdingRegisters.registers.servoValue,
          holdingRegisters.registers.settings.servoMinAngle,
          holdingRegisters.registers.settings.servoMaxAngle)))
  {
    turnOffLed(500);
  }
}

void setup()
{
  EEPROM.begin(512);
  loadSettings(holdingRegisters.registers.settings);
  Serial.begin(115200);

  for (int i = 0; i < dsMaxCount; i++)
  {
    inputRegisters.registers.dsTemp[i] = NAN;
  }

  holdingRegisters.registers.servoValue = holdingRegisters.registers.settings.servoStartAngle;
  modbusLogic.configureHoldingRegisters(holdingRegisters.array, numHoldingRegisters);
  modbusLogic.configureInputRegisters(inputRegisters.array, numInputRegisters);

  MODBUS_SERIAL.begin(MODBUS_BAUD);
  rtuComm.begin(MODBUS_BAUD, MODBUS_CONFIG);

  pinMode(LED_BUILTIN, OUTPUT);

  moveServo();
  shutterServo.setEnabled(true);

  temperatureSensors.begin(NonBlockingDallas::resolution_12, tempUpdateInterval);
  temperatureSensors.onTemperatureChange(handleTemperatureChange);
  temperatureSensors.onDeviceDisconnected(deviceDisconnected);

  Serial.print("DS Sensor count: ");
  Serial.println(temperatureSensors.getSensorsCount());
  for (int i = 0; i < temperatureSensors.getSensorsCount(); i++)
  {
    DeviceAddress address;
    temperatureSensors.getDeviceAddress(i, address);
    memcpy(inputRegisters.registers.sensorIds[i], address, 8);
  }
  digitalWrite(LED_BUILTIN, HIGH);
}

unsigned long lastReadTime = 0;
void readThermocoupleTemp()
{
  unsigned long now = millis();
  if (now - lastReadTime > tempUpdateInterval)
  {
    lastReadTime = now;
    inputRegisters.registers.termocoupleTemp = thermocouple.readCelsius();
  }
}

typedef void (*FunctionHandler)(uint8_t *data);

void saveSettingsCommand(uint8_t *data)
{
  saveSettings(holdingRegisters.registers.settings);
  turnOffLed(500);
}

void setSensorId(uint8_t *data)
{
  uint8_t index = data[0];
  uint8_t connectedSensorId = data[1];
  Serial.print("Set sensor id, index = ");
  Serial.print(index);
  Serial.print(" connected sensor index = ");
  Serial.println(connectedSensorId);
  if (index < dsMaxCount && connectedSensorId < temperatureSensors.getSensorsCount())
  {
    temperatureSensors.getDeviceAddress(connectedSensorId, holdingRegisters.registers.settings.sensorIds[index]);
    Serial.println(temperatureSensors.convertDeviceAddressToString(holdingRegisters.registers.settings.sensorIds[index]));
  }
  turnOffLed(500);
}

const uint8_t startFunctionCode = 0x64;

const uint8_t functionsCount = 2;

FunctionHandler functionHandlers[functionsCount] = {
    saveSettingsCommand,
    setSensorId};

void handleModbus()
{
  ModbusADU adu;
  uint8_t error = rtuComm.readAdu(adu);
  if (error)
    return;
  uint8_t unitId = adu.getUnitId();
  if (unitId != MODBUS_UNIT_ID && unitId != 0)
    return;
  uint8_t funCode = adu.getFunctionCode();

  if (funCode >= startFunctionCode && funCode < startFunctionCode + functionsCount)
  {
    functionHandlers[funCode - startFunctionCode](adu.data);
    rtuComm.writeAdu(adu);
    return;
  }
  modbusLogic.processPdu(adu);
  if (unitId != 0)
    rtuComm.writeAdu(adu);
}

void handleButtons()
{
  button1.tick();
  button2.tick();
  if (button1.isClick())
  {
    if (holdingRegisters.registers.servoValue > shutterButtonMoveStep)
    {
      holdingRegisters.registers.servoValue -= shutterButtonMoveStep;
    }
    else
    {
      holdingRegisters.registers.servoValue = 0;
    }
  }
  if (button1.isHold())
  {
    holdingRegisters.registers.servoValue = 0;
  }

  if (button2.isClick())
  {
    if (holdingRegisters.registers.servoValue + shutterButtonMoveStep < 100)
    {
      holdingRegisters.registers.servoValue += shutterButtonMoveStep;
    }
    else
    {
      holdingRegisters.registers.servoValue = 100;
    }
  }
  if (button2.isHold())
  {
    holdingRegisters.registers.servoValue = 100;
  }
}

void printAdress(const char *name, void *startAddress, void *address)
{
  ptrdiff_t offset = (const char *)address - (const char *)startAddress;
  Serial.printf("%s: %#04x\r\n", name, offset / 2);
}

#define PRINT_REG_ADD(name) printAdress(#name, startAddress, name)

#define PRINT_H_REG_ADDR(name) printAdress(#name, &holdingRegisters, &holdingRegisters.registers.name)

#define PRINT_I_REG_ADDR(name) printAdress(#name, &inputRegisters, &inputRegisters.registers.name)

void printHoldingRegistersAddresses()
{
  Serial.print("Holding Registers Addresses:\r\n");
  PRINT_H_REG_ADDR(servoValue);
  PRINT_H_REG_ADDR(settings);
  PRINT_H_REG_ADDR(settings.servoMinAngle);
  PRINT_H_REG_ADDR(settings.servoMaxAngle);
  PRINT_H_REG_ADDR(settings.servoStartAngle);
  PRINT_H_REG_ADDR(settings.shutterCloseTemp);
  PRINT_H_REG_ADDR(settings.sensorIds[0]);
  PRINT_H_REG_ADDR(settings.sensorIds[1]);
  Serial.print("Input Registers Addresses:\r\n");
  PRINT_I_REG_ADDR(dsTemp[0]);
  PRINT_I_REG_ADDR(dsTemp[1]);
  PRINT_I_REG_ADDR(termocoupleTemp);
  PRINT_I_REG_ADDR(sensorIds[0]);
  PRINT_I_REG_ADDR(sensorIds[1]);
  Serial.flush();
}

void loop()
{
  if (Serial.available() > 0)
  {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input == "regs")
    {
      printHoldingRegistersAddresses();
    }
  }
  temperatureSensors.update();
  if (ledOnTime != 0 && ledOnTime < millis())
  {
    digitalWrite(LED_BUILTIN, HIGH);
    ledOnTime = 0;
  }
  handleButtons();
  readThermocoupleTemp();
  handleModbus();
  moveServo();
}
