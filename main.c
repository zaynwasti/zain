#include <xc.h>

// --- CONFIGURATION BITS ---
#pragma config FOSC = XT, WDTE = OFF, PWRTE = OFF, BOREN = ON, LVP = OFF

#define _XTAL_FREQ 4000000

// Shared counters for software timing extension
unsigned int t0_count = 0; 
unsigned int t1_count = 0;

void __interrupt() ISR(void) {
    // --- TIMER 0 HANDLER (8-bit) ---
    // Objective: Toggle RB0 every 1 second [cite: 79]
    if (INTCONbits.TMR0IF) { 
        TMR0 = 61;             // Reload for 50ms interval [cite: 233, 342]
        t0_count++;
        if (t0_count >= 20) {  // 50ms * 20 = 1s
            PORTBbits.RB0 = ~PORTBbits.RB0; 
            t0_count = 0;
        }
        INTCONbits.TMR0IF = 0; // MUST clear flag manually [cite: 71, 335, 359]
    }

    // --- TIMER 1 HANDLER (16-bit) ---
    // Objective: Toggle RB2 every 2 seconds [cite: 304]
    // Note: Timer1 is 16-bit, so it can count to 65535 [cite: 297, 337]
    if (PIR1bits.TMR1IF) { 
        // Example Preload for Timer1 (calculated for 100ms intervals)
        // Math: 1:8 Prescaler, 100ms = 12,500 ticks. 65536 - 12500 = 53036 (0xCF2C)
        TMR1H = 0xCF;          // Load High Byte [cite: 339, 340]
        TMR1L = 0x2C;          // Load Low Byte [cite: 339, 340]
        
        t1_count++;
        if (t1_count >= 20) {  // 100ms * 20 = 2 seconds
            PORTBbits.RB2 = ~PORTBbits.RB2; // Toggle LED 3 [cite: 302]
            t1_count = 0;
        }
        PIR1bits.TMR1IF = 0;   // Clear Timer1 flag [cite: 314, 335]
    }
}

int main(void) {
    // I/O Setup
    TRISBbits.TRISB0 = 0; // LED 1
    TRISBbits.TRISB2 = 0; // LED 3 [cite: 302]
    TRISDbits.TRISD0 = 0; // LED 2 (Main loop)
    
    // Timer0 Config [cite: 61, 65]
    OPTION_REG = 0x07;    // Prescaler 1:256, Internal Clock [cite: 270, 271, 272]
    TMR0 = 61;

    // Timer1 Config [cite: 310, 314]
    T1CONbits.T1CKPS = 0b11; // 1:8 Prescaler
    T1CONbits.TMR1ON = 1;    // Turn Timer1 ON
    TMR1H = 0xCF; TMR1L = 0x2C;

    // Interrupt Enable [cite: 320, 322]
    INTCONbits.TMR0IE = 1; // Timer0 Enable [cite: 70]
    PIE1bits.TMR1IE = 1;   // Timer1 Enable [cite: 326]
    INTCONbits.PEIE = 1;   // PERIPHERAL Interrupt Enable (Required for TMR1) [cite: 312, 324]
    INTCONbits.GIE = 1;    // GLOBAL Interrupt Enable [cite: 68, 323]

    while(1) {
        // Foreground task: Blinks fast, unaffected by background timers [cite: 83, 349]
        PORTDbits.RD0 = 1;
        __delay_ms(100);
        PORTDbits.RD0 = 0;
        __delay_ms(100);
    }
}