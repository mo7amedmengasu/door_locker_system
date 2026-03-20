#ifndef STORAGE_H
#define STORAGE_H

#include "../config.h"

void Storage_Init(void);

// Password Functions
void Storage_SavePassword(uint8_t* pass);
bool Storage_CheckPassword(uint8_t* input_pass);
bool Storage_IsPasswordSaved(void); // <--- NEW

// Time Value Functions
void Storage_SaveHoldTime(uint32_t time);
uint32_t Storage_ReadHoldTime(void);

#endif