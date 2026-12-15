#ifndef EEPROM_H
#define EEPROM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint8_t EEPROM_Read(uint8_t addr);
void    EEPROM_Write(uint8_t addr, uint8_t data);

#ifdef __cplusplus
}
#endif

#endif /* EEPROM_H */
