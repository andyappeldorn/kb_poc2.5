#ifndef NVM_WRITE_H
#define NVM_WRITE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool     NVM_EraseAppSection(void);
bool     NVM_WritePage(uint16_t addr, const uint8_t *data);
bool     NVM_IsAppAddress(uint16_t addr);
uint16_t NVM_CalcAppCRC(uint8_t size_pages);
void     NVM_JumpToApp(void) __attribute__((noreturn));

uint16_t NVM_GetAppStartAddr(void);
uint16_t NVM_GetAppEndAddr(void);

#ifdef __cplusplus
}
#endif

#endif /* NVM_WRITE_H */
