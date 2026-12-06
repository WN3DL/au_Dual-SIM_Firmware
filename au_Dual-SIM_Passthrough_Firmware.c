/*
 * Project: au Dual-SIM Passthrough Firmware
 * Version: 0.2
 *
 * Copyright (C) 2026 WN3DL
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Licensed under the GNU GPLv3 only (no warranty; see LICENSE).
 */

#include <C8051F300.h>

unsigned int ETU_TICKS;
unsigned int HALF_ETU_TICKS;
unsigned char idata buffer[112]; 

// ==========================================
// Hardware Pin Definitions
// ==========================================
sbit IO_Phone  = P0^0;  
sbit RST_Phone = P0^1;  
sbit IO_au     = P0^3;  
sbit RST_au    = P0^4;  

// ==========================================
// Delay Timing Engine
// ==========================================
void Delay_1us(void) 
{
    unsigned char i = 4;
    while(i--);
}

void Delay_Ticks(unsigned int ticks) 
{
    unsigned int reload;
    if (ticks > 45) reload = 65536 - (ticks - 45); 
    else            reload = 65536 - 1;
    
    TR0 = 0; TF0 = 0;              
    TMOD = (TMOD & 0xF0) | 0x01; 
    CKCON |= 0x08;               
    TH0 = reload >> 8; TL0 = reload & 0xFF;
    
    TR0 = 1; while (!TF0); TR0 = 0;
}

// ==========================================
// Buffered receive (Timer 2 zero-drift sync)
// ==========================================
unsigned char Receive_Burst_Phone(void) 
{
    unsigned char len = 0;
    unsigned int timeout;
    unsigned char i, data_byte;

    while(1) 
    {
        Delay_Ticks(ETU_TICKS + HALF_ETU_TICKS); 
        
        TMR2L = (65536 - ETU_TICKS) & 0xFF;
        TMR2H = (65536 - ETU_TICKS) >> 8;
        TF2H = 0; TR2 = 1; 
        
        data_byte = 0;
        for (i = 0; i < 8; i++) {
            if (IO_Phone) data_byte |= (1 << i);
            while(!TF2H); TF2H = 0; 
        }
        if (len < 110) buffer[len++] = data_byte; 
        
        while(!TF2H); TF2H = 0; // Skip parity bit
        while(!TF2H); TF2H = 0; // Skip stop bit
        TR2 = 0;

        timeout = 0;
        while (IO_Phone == 1) 
        {
            Delay_Ticks(245); timeout++; RST_au = RST_Phone; 
            if (timeout > 2000) return len; // 20ms idle timeout (end of burst)
        }
    }
}

unsigned char Receive_Burst_au(void) 
{
    unsigned char len = 0;
    unsigned int timeout;
    unsigned char i, data_byte;

    while(1) 
    {
        Delay_Ticks(ETU_TICKS + HALF_ETU_TICKS);
        
        TMR2L = (65536 - ETU_TICKS) & 0xFF;
        TMR2H = (65536 - ETU_TICKS) >> 8;
        TF2H = 0; TR2 = 1; 
        
        data_byte = 0;
        for (i = 0; i < 8; i++) {
            if (IO_au) data_byte |= (1 << i);
            while(!TF2H); TF2H = 0; 
        }
        if (len < 110) buffer[len++] = data_byte;
        
        while(!TF2H); TF2H = 0; 
        while(!TF2H); TF2H = 0; 
        TR2 = 0;

        timeout = 0;
        while (IO_au == 1) 
        {
            Delay_Ticks(245); timeout++; RST_au = RST_Phone; 
            if (timeout > 2000) return len; 
        }
    }
}

// ==========================================
// Buffered transmit (Timer 2 zero-drift sync)
// ==========================================
void Send_Burst_au(unsigned char len) 
{
    unsigned char k, i, parity, data_byte;
    for(k = 0; k < len; k++) {
        data_byte = buffer[k]; parity = 0;
        IO_au = 0; 
        TMR2L = (65536 - ETU_TICKS) & 0xFF;
        TMR2H = (65536 - ETU_TICKS) >> 8;
        TF2H = 0; TR2 = 1; 
        while(!TF2H); TF2H = 0; 
        
        for (i = 0; i < 8; i++) {
            if (data_byte & (1 << i)) {
                P0MDOUT |= 0x08; IO_au = 1; Delay_1us(); P0MDOUT &= ~0x08; parity++;
            } else { IO_au = 0; }
            while(!TF2H); TF2H = 0; 
        }
        
        if (parity % 2 == 0) { IO_au = 0; } 
        else { P0MDOUT |= 0x08; IO_au = 1; Delay_1us(); P0MDOUT &= ~0x08; }
        while(!TF2H); TF2H = 0; 
        
        P0MDOUT |= 0x08; IO_au = 1; Delay_1us(); P0MDOUT &= ~0x08;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; 
        TR2 = 0; 
    }
}

void Send_Burst_Phone(unsigned char len) 
{
    unsigned char k, i, parity, data_byte;
    for(k = 0; k < len; k++) {
        data_byte = buffer[k]; parity = 0;
        IO_Phone = 0; 
        TMR2L = (65536 - ETU_TICKS) & 0xFF;
        TMR2H = (65536 - ETU_TICKS) >> 8;
        TF2H = 0; TR2 = 1; 
        while(!TF2H); TF2H = 0; 
        
        for (i = 0; i < 8; i++) {
            if (data_byte & (1 << i)) {
                P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; parity++;
            } else { IO_Phone = 0; }
            while(!TF2H); TF2H = 0; 
        }
        
        if (parity % 2 == 0) { IO_Phone = 0; } 
        else { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; }
        while(!TF2H); TF2H = 0; 
        
        P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; 
        TR2 = 0; 
    }
}

// ==========================================
// Bit-level active proxy (for long responses)
// ==========================================
void Proxy_Response_Until_Next_Command(void) 
{
    bit au_driving = 0;
    
    while(1) 
    {
        RST_au = RST_Phone;
        if (RST_Phone == 0) return; // Exit on phone reset
        
        if (!au_driving) 
        {
            if (IO_au == 0) 
            {
                IO_Phone = 0;    // Card pulled low, mirror low to phone
                au_driving = 1;
            } 
            else if (IO_Phone == 0) 
            {
                // Exit condition:
                // When bus is idle, if phone pulls low, a new command has started.
                // Return immediately so main loop can run Receive_Burst_Phone.
                return; 
            }
        } 
        else 
        {
            if (IO_au == 1) 
            {
                // Card released, drive phone line high with brief push-pull boost
                P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01;
                au_driving = 0;
            }
        }
    }
}

// ==========================================
// Initialization & Clock Frequency Measurement
// ==========================================
void Measure_Clock_And_Init(void) 
{
    unsigned int timer1_val;
    unsigned long calc_temp;

    PCA0MD &= ~0x40; OSCICN = 0x07;   
    P0MDOUT = 0x10;  XBR0 = 0x03; XBR2 = 0x42; P0 = 0xFF;       
    
    TMOD = 0x15; CKCON |= 0x10;   
    TMR2CN = 0x00; CKCON |= 0x60; 

    TH0 = 0; TL0 = 0; TR0 = 1; while (TL0 == 0); TR0 = 0;
    TH0 = 0; TL0 = 0; TH1 = 0; TL1 = 0;
    TR1 = 1; TR0 = 1; while (TH0 == 0); TR1 = 0; TR0 = 0; 
    
    timer1_val = (TH1 << 8) | TL1;
    calc_temp = (unsigned long)timer1_val * 93;
    ETU_TICKS = (unsigned int)(calc_temp / 64);
    HALF_ETU_TICKS = ETU_TICKS / 2;

    TMR2RLL = (65536 - ETU_TICKS) & 0xFF;
    TMR2RLH = (65536 - ETU_TICKS) >> 8;

    XBR0 = 0x00; XBR2 = 0x40;
}

// ==========================================
// Main function
// ==========================================
void main(void) 
{
    unsigned char len;
    bit is_atr_done = 0;
    unsigned char atr_bytes_seen = 0; 
    
    Measure_Clock_And_Init();

    while (1) 
    {
        RST_au = RST_Phone;
        
        if (RST_Phone == 0) {
            while (RST_Phone == 0) { RST_au = 0; }
            is_atr_done = 0;
            atr_bytes_seen = 0;
        }

        if (!is_atr_done) 
        {
            // Phase A: Capture and patch ATR
            if (IO_au == 0) 
            {
                len = Receive_Burst_au();     
                if (len == 1 && buffer[0] == 0xFF) continue;
                atr_bytes_seen += len;

                if (len >= 13 && (buffer[0] == 0x3B || buffer[0] == 0x3F) && (buffer[1] == 0x96 || buffer[1] == 0x97) && buffer[2] == 0x95) {
                    buffer[2] = 0x11; 
                    buffer[len - 1] ^= (0x95 ^ 0x11); 
                }
                else if (len >= 12 && (buffer[0] == 0x96 || buffer[0] == 0x97) && buffer[1] == 0x95 && buffer[2] == 0x80) {
                    buffer[1] = 0x11;                 
                    buffer[11] ^= (0x95 ^ 0x11);      
                }
                
                Send_Burst_Phone(len);        
                
                if (atr_bytes_seen >= 13) is_atr_done = 1; 
            }
        }
        else 
        {
            // Phase B: Normal APDU exchange
            if (IO_Phone == 0) 
            {
                // 1. Buffer short command from phone (A0 A4 00 00 02...)
                len = Receive_Burst_Phone();  
                if (len == 1 && buffer[0] == 0xFF) continue;
                
                // 2. Forward command to au IC Card
                Send_Burst_au(len);           
                
                // 3. Switch to bit-level proxy for long card responses;
                // exits automatically when the phone pulls low for the next command.
                Proxy_Response_Until_Next_Command();
            }
        }
    }
}