#ifndef MLX90614_H
#define MLX90614_H

#include "GlobalDefs.h"
#include <Adafruit_MLX90614.h>

extern float mlxObjTemp;
extern float mlxAmbTemp;
extern uint32_t mlxReadTime;
extern bool mlxInitialized;

// New: Pass custom I2C bus
void mlxInit(TwoWire &wireBus = Wire1);  // Default to Wire1
void mlxReadTemps();
void drawMLXBody();
bool isMLXDataFresh(uint32_t maxAgeMs = 5000);

#endif