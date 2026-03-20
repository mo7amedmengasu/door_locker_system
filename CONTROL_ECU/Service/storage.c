#include "storage.h"
#include "../HAL/uart_service.h"

#define PASS_ADDR 0x0000 
#define TIME_ADDR 0x0010 

void Storage_Init(void) {
    SysCtlPeripheralEnable(SYSCTL_PERIPH_EEPROM0);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_EEPROM0)) {}
    EEPROMInit();
}

void Storage_SavePassword(uint8_t* pass) {
    uint32_t data[2];
    data[0] = pass[0] | (pass[1] << 8) | (pass[2] << 16) | (pass[3] << 24);
    data[1] = pass[4];
    EEPROMProgram(data, PASS_ADDR, 8);
}

bool Storage_CheckPassword(uint8_t* input_pass) {
    uint32_t read_data[2];
    EEPROMRead(read_data, PASS_ADDR, 8);
    
    // Manually extract bytes from the 32-bit EEPROM words to match your logic
    UART_PrintHex((read_data[0] >> 0)  & 0xFF); // Byte 0
    UART_PrintHex((read_data[0] >> 8)  & 0xFF); // Byte 1
    UART_PrintHex((read_data[0] >> 16) & 0xFF); // Byte 2
    UART_PrintHex((read_data[0] >> 24) & 0xFF); // Byte 3
    UART_PrintHex((read_data[1] >> 0)  & 0xFF); // Byte 4
    UART_PrintString("]\r\n");
    // --- DEBUGGING END ---
    
    
    if(input_pass[0] != (read_data[0] & 0xFF)) return false;
    if(input_pass[1] != ((read_data[0] >> 8) & 0xFF)) return false;
    if(input_pass[2] != ((read_data[0] >> 16) & 0xFF)) return false;
    if(input_pass[3] != ((read_data[0] >> 24) & 0xFF)) return false;
    if(input_pass[4] != (read_data[1] & 0xFF)) return false;
    
    return true;
}

// Checks if the EEPROM contains a set password (not 0xFF)
bool Storage_IsPasswordSaved(void) {
    uint32_t read_data[2];
    EEPROMRead(read_data, PASS_ADDR, 8);
    // If the first word is all 1s, it's likely empty/factory default
    if(read_data[0] == 0xFFFFFFFF) return false;
    return true;
}

void Storage_SaveHoldTime(uint32_t time) {
    EEPROMProgram(&time, TIME_ADDR, sizeof(time));
}

uint32_t Storage_ReadHoldTime(void) {
    uint32_t time;
    EEPROMRead(&time, TIME_ADDR, sizeof(time));
    if(time < 1 || time > 60) return 3; // Default 3s if invalid
    return time;
}