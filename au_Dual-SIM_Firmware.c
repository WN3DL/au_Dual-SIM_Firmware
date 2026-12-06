/*
 * Project: au Dual-SIM Firmware
 * Version: 0.6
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
sbit IO_GSM    = P0^5;  
sbit RST_GSM   = P0^6;  

// ==========================================
// Delay Timing Engine
// ==========================================
void Delay_1us(void) { unsigned char i = 4; while(i--); }

void Delay_Ticks(unsigned int ticks) 
{
    unsigned int reload;
    if (ticks > 45) reload = 65536 - (ticks - 45); else reload = 65536 - 1;
    TR0 = 0; TF0 = 0; TMOD = (TMOD & 0xF0) | 0x01; CKCON |= 0x08;               
    TH0 = reload >> 8; TL0 = reload & 0xFF;
    TR0 = 1; while (!TF0); TR0 = 0;
}

// ==========================================
// Handset (ME) Interface Tx/Rx
// ==========================================
unsigned char Receive_Burst_Phone(void) 
{
    unsigned char len = 0; unsigned int timeout = 0; unsigned char i, data_byte;
    
    while (IO_Phone == 1) {
        Delay_Ticks(245); timeout++; RST_au = RST_Phone; RST_GSM = RST_Phone;
        if (timeout > 50000) return 0; 
    }

    while(1) {
        Delay_Ticks(ETU_TICKS + HALF_ETU_TICKS); 
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; 
        data_byte = 0;
        for (i = 0; i < 8; i++) { if (IO_Phone) data_byte |= (1 << i); while(!TF2H); TF2H = 0; }
        if (len < 110) buffer[len++] = data_byte; 
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0;

        timeout = 0;
        while (IO_Phone == 1) {
            Delay_Ticks(245); timeout++; RST_au = RST_Phone; RST_GSM = RST_Phone;
            if (timeout > 2000) return len; 
        }
    }
}

void Send_Burst_Phone(unsigned char len) 
{
    unsigned char k, i, parity, data_byte;
    if (len == 0) return;
    for(k = 0; k < len; k++) {
        data_byte = buffer[k]; parity = 0; IO_Phone = 0; 
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; while(!TF2H); TF2H = 0; 
        for (i = 0; i < 8; i++) {
            if (data_byte & (1 << i)) { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; parity++; } 
            else { IO_Phone = 0; }
            while(!TF2H); TF2H = 0; 
        }
        if (parity % 2 == 0) { IO_Phone = 0; } else { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; }
        while(!TF2H); TF2H = 0; 
        P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0; 
    }
}

// ==========================================
// Physical au IC Card Interface Tx/Rx
// ==========================================
unsigned char Receive_Burst_au(void) 
{
    unsigned char len = 0; unsigned int timeout = 0; unsigned char i, data_byte;
    
    while (IO_au == 1) {
        Delay_Ticks(245); timeout++; RST_au = RST_Phone; 
        if (timeout > 50000) return 0; 
    }

    while(1) {
        Delay_Ticks(ETU_TICKS + HALF_ETU_TICKS);
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; 
        data_byte = 0;
        for (i = 0; i < 8; i++) { if (IO_au) data_byte |= (1 << i); while(!TF2H); TF2H = 0; }
        if (len < 110) buffer[len++] = data_byte;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0;

        timeout = 0;
        while (IO_au == 1) {
            Delay_Ticks(245); timeout++; RST_au = RST_Phone; 
            if (timeout > 2000) return len; 
        }
    }
}

void Send_Burst_au(unsigned char len) 
{
    unsigned char k, i, parity, data_byte;
    if (len == 0) return;
    for(k = 0; k < len; k++) {
        data_byte = buffer[k]; parity = 0; IO_au = 0; 
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; while(!TF2H); TF2H = 0; 
        for (i = 0; i < 8; i++) {
            if (data_byte & (1 << i)) { P0MDOUT |= 0x08; IO_au = 1; Delay_1us(); P0MDOUT &= ~0x08; parity++; } 
            else { IO_au = 0; }
            while(!TF2H); TF2H = 0; 
        }
        if (parity % 2 == 0) { IO_au = 0; } else { P0MDOUT |= 0x08; IO_au = 1; Delay_1us(); P0MDOUT &= ~0x08; }
        while(!TF2H); TF2H = 0; 
        P0MDOUT |= 0x08; IO_au = 1; Delay_1us(); P0MDOUT &= ~0x08;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0; 
    }
}

void Proxy_Response_au_to_phone(void) 
{
    unsigned int timeout = 0; bit last_state = 1;
    while(IO_au == 1) {
        RST_au = RST_Phone; if (RST_Phone == 0) return; if (IO_Phone == 0) return;  
    }
    while(1) {
        if (IO_au == 0) { IO_Phone = 0; last_state = 0; timeout = 0; } 
        else {
            if (last_state == 0) { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; last_state = 1; }
            if (IO_Phone == 0) return; // ME claims the I/O bus; exit immediately
            Delay_1us(); timeout++;
            if (timeout > 15000) return; 
        }
    }
}

// ==========================================
// Physical GSM SIM Card Interface Tx/Rx
// ==========================================
unsigned char Receive_Burst_GSM(void) 
{
    unsigned char len = 0; unsigned int timeout = 0; unsigned char i, data_byte;
    
    while (IO_GSM == 1) {
        Delay_Ticks(245); timeout++; RST_GSM = RST_Phone; 
        if (timeout > 50000) return 0; 
    }

    while(1) {
        Delay_Ticks(ETU_TICKS + HALF_ETU_TICKS);
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; 
        data_byte = 0;
        for (i = 0; i < 8; i++) { if (IO_GSM) data_byte |= (1 << i); while(!TF2H); TF2H = 0; }
        if (len < 110) buffer[len++] = data_byte;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0;

        timeout = 0;
        while (IO_GSM == 1) {
            Delay_Ticks(245); timeout++; RST_GSM = RST_Phone; 
            if (timeout > 2000) return len; 
        }
    }
}

void Send_Burst_GSM(unsigned char len) 
{
    unsigned char k, i, parity, data_byte;
    if (len == 0) return;
    for(k = 0; k < len; k++) {
        data_byte = buffer[k]; parity = 0; IO_GSM = 0; 
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; while(!TF2H); TF2H = 0; 
        for (i = 0; i < 8; i++) {
            if (data_byte & (1 << i)) { P0MDOUT |= 0x20; IO_GSM = 1; Delay_1us(); P0MDOUT &= ~0x20; parity++; } 
            else { IO_GSM = 0; }
            while(!TF2H); TF2H = 0; 
        }
        if (parity % 2 == 0) { IO_GSM = 0; } else { P0MDOUT |= 0x20; IO_GSM = 1; Delay_1us(); P0MDOUT &= ~0x20; }
        while(!TF2H); TF2H = 0; 
        P0MDOUT |= 0x20; IO_GSM = 1; Delay_1us(); P0MDOUT &= ~0x20;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0; 
    }
}

void Proxy_Response_GSM_to_phone(void) 
{
    unsigned int timeout = 0; bit last_state = 1;
    while(IO_GSM == 1) {
        RST_GSM = RST_Phone; if (RST_Phone == 0) return; if (IO_Phone == 0) return;  
    }
    while(1) {
        if (IO_GSM == 0) { IO_Phone = 0; last_state = 0; timeout = 0; } 
        else {
            if (last_state == 0) { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; last_state = 1; }
            if (IO_Phone == 0) return; // ME claims the I/O bus; exit immediately
            Delay_1us(); timeout++;
            if (timeout > 15000) return; 
        }
    }
}

// ==========================================
// Initialization & Clock Frequency Measurement
// ==========================================
void Measure_Clock_And_Init(void) 
{
    unsigned int timer1_val; unsigned long calc_temp;
    PCA0MD &= ~0x40; OSCICN = 0x07;   
    
    // Configure P0.4 (au RST) and P0.6 (GSM RST) as push-pull outputs (0x10 | 0x40 = 0x50)
    P0MDOUT = 0x50;  
    XBR0 = 0x03; XBR2 = 0x42; P0 = 0xFF;       
    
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
// Main Program
// ==========================================
void main(void) 
{
    unsigned char len;
    bit is_atr_done = 0;
    unsigned char atr_bytes_seen = 0; 
    unsigned char current_card = 0; // 0 = au, 1 = GSM
    
    Measure_Clock_And_Init();

    while (1) 
    {
        RST_au = RST_Phone;
        RST_GSM = RST_Phone;
        
        if (RST_Phone == 0) {
            while (RST_Phone == 0) { RST_au = 0; RST_GSM = 0; }
            is_atr_done = 0;
            atr_bytes_seen = 0;
            current_card = 0; // Default routing to the physical au IC Card
        }

        if (!is_atr_done) 
        {
            if (IO_au == 0) 
            {
                len = Receive_Burst_au();     
                
                // Filter 0xFF glitch only on the very first byte (byte 0) after reset
                if (len == 1 && buffer[0] == 0xFF && atr_bytes_seen == 0) continue; 
                if (len == 0) continue;
                
                atr_bytes_seen += len;

                if (len >= 13 && (buffer[0] == 0x3B || buffer[0] == 0x3F) && 
                   (buffer[1] == 0x96 || buffer[1] == 0x97 || buffer[1] == 0x9F) && 
                   (buffer[2] == 0x95 || buffer[2] == 0x96)) {
                    // First recalculate and patch the XOR checksum (TCK) using the original buffer[2]
                    buffer[len - 1] ^= (buffer[2] ^ 0x11); 
                    // Then force TA1 (baud rate factor) down to 0x11
                    buffer[2] = 0x11; 
                }
                else if (len >= 12 && 
                        (buffer[0] == 0x96 || buffer[0] == 0x97 || buffer[0] == 0x9F) && 
                        (buffer[1] == 0x95 || buffer[1] == 0x96) && 
                        (buffer[2] == 0x80 || buffer[2] == 0xC0)) {
                    // Similarly, in the truncated case, patch the XOR checksum (TCK) using the original buffer[1]
                    buffer[len - 1] ^= (buffer[1] ^ 0x11);      
                    buffer[1] = 0x11;                 
                }
                
                Send_Burst_Phone(len);           
                
                if (atr_bytes_seen >= 13) is_atr_done = 1; 
            }
        }
        else 
        {
            // Normal APDU exchange
            if (IO_Phone == 0) 
            {
                len = Receive_Burst_Phone();  
                
                // Removed: if (len == 1 && buffer[0] == 0xFF) continue;
                // 0xFF during the APDU phase is valid and critical data; it must never be discarded
                
                if (len == 0) continue;
                
                // ==========================================
                // Core: Intercept SELECT FILE APDU
                // buffer[1] == 0xA4 (INS: SELECT), buffer[4] == 0x02 (Lc = 2-byte FID parameter)
                // ==========================================
                if (len == 5 && buffer[1] == 0xA4 && buffer[4] == 0x02) 
                {
                    unsigned char cla = buffer[0];
                    unsigned char p1 = buffer[2];
                    unsigned char p2 = buffer[3];
                    unsigned char fid_h, fid_l;
                    
                    // 1. Spoof card by sending a Fake ACK (0xA4) to ME
                    buffer[0] = 0xA4;
                    Send_Burst_Phone(1);
                    
                    // 2. Wait for ME to send the 2-byte FID
                    len = Receive_Burst_Phone();
                    
                    if (len == 2) 
                    {
                        fid_h = buffer[0];
                        fid_l = buffer[1];
                        
                        // 3. Determine target card based on FID
                        if (fid_h == 0x7F && fid_l == 0x20) {
                            current_card = 1; // Target DF_GSM -> switch to physical GSM SIM Card
                        } else if (fid_h == 0x3F && fid_l == 0x00) {
                            current_card = 0; // Target MF root -> switch back to physical au IC Card
                        } else if (fid_h == 0x7F && fid_l == 0x25) {
                            current_card = 0; // Target DF_CDMA -> switch back to physical au IC Card
                        }
                        
                        // 4. Rebuild 5-byte APDU header and forward to the selected target card
                        buffer[0] = cla; buffer[1] = 0xA4; buffer[2] = p1; buffer[3] = p2; buffer[4] = 0x02;
                        if (current_card == 1) Send_Burst_GSM(5);
                        else                   Send_Burst_au(5);
                        
                        // 5. Receive actual procedure byte (ACK) or error status words from target card
                        if (current_card == 1) len = Receive_Burst_GSM();
                        else                   len = Receive_Burst_au();
                        
                        if (len == 1) 
                        {
                            // Card acknowledged; forward the 2-byte FID to it
                            buffer[0] = fid_h; buffer[1] = fid_l;
                            if (current_card == 1) Send_Burst_GSM(2);
                            else                   Send_Burst_au(2);
                            
                            // Proxy the extended response data and SW1/SW2 from card to ME
                            if (current_card == 1) Proxy_Response_GSM_to_phone();
                            else                   Proxy_Response_au_to_phone();
                        } 
                        else if (len > 0)
                        {
                            Send_Burst_Phone(len);
                        }
                    }
                } 
                else 
                {
                    // Forward regular commands directly to the active card channel
                    if (current_card == 1) 
                    {
                        Send_Burst_GSM(len);
                        Proxy_Response_GSM_to_phone();
                    } 
                    else 
                    {
                        Send_Burst_au(len);           
                        Proxy_Response_au_to_phone();
                    }
                }
            }
        }
    }
}
