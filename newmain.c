//==================================================================
// ELEPHANT DETECTION SYSTEM - FINAL CORRECT VERSION
// PIC16F877A | 20MHz Crystal | Proteus 8
//
// CONFIRMED FROM SCHEMATIC:
//   TRIG = RA4  (Pin 7)
//   ECHO = RA5  (Pin 6 - RA5/AN4/SS/C2OUT)
//
// TRISA = 0x22 = 0b00100010
//   RA1 = 1  input  (LDR analog)
//   RA4 = 0  output (TRIG)
//   RA5 = 1  input  (ECHO)
//==================================================================

#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = OFF
#pragma config BOREN = ON
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF

#include <xc.h>
#include <stdio.h>
#include <string.h>

#define _XTAL_FREQ 20000000

//==================================================================
// PIN DEFINITIONS
//==================================================================

// Digital Sensors - PORTD
#define PIR         RD0
#define VIBRATION   RD1
#define IR_BEAM     RD2

// HCSR04 - CONFIRMED FROM SCHEMATIC
#define TRIGGER     RA4         // Pin 7  - OUTPUT
#define ECHO        RA5         // Pin 6  - INPUT

// LDR
#define LDR         RA1         // Pin 3  - Analog

// Outputs - PORTC
#define GREEN_LED   RC0
#define YELLOW_LED  RC1
#define RED_LED     RC2
#define BUZZER      RD5
#define RELAY       RC4
#define DETERRENT   RC5

// LCD - PORTB
#define LCD_RS      RB0
#define LCD_EN      RB2
#define LCD_D4      RB3
#define LCD_D5      RB4
#define LCD_D6      RB5
#define LCD_D7      RB6

//==================================================================
// FUNCTION PROTOTYPES
//==================================================================

void Delay_ms(unsigned int ms);
void Delay_us(unsigned int us);
void ADC_Init(void);
unsigned int ADC_Read(void);
void Timer1_Init(void);
unsigned int GetDistance(void);
void LCD_Init(void);
void LCD_Cmd(unsigned char cmd);
void LCD_Data(unsigned char data);
void LCD_String(const char *str);
void LCD_Clear(void);
void LCD_SetCursor(unsigned char row, unsigned char col);
void UpdateDisplay(void);

//==================================================================
// GLOBAL VARIABLES
//==================================================================

char lcd_buffer[17];
unsigned int danger_score = 0;
unsigned int last_score   = 999;

//==================================================================
// DELAYS
//==================================================================

void Delay_ms(unsigned int ms)
{
    for(unsigned int i = 0; i < ms; i++)
        __delay_ms(1);
}

void Delay_us(unsigned int us)
{
    for(unsigned int i = 0; i < us; i++)
        __delay_us(1);
}

//==================================================================
// ADC - LDR on RA1
//==================================================================

void ADC_Init(void)
{
    ADCON0 = 0x49;      // Channel 1 (RA1), ADC ON
    ADCON1 = 0x84;      // Only RA1 analog, rest digital
}

unsigned int ADC_Read(void)
{
    ADCON0 = 0x49;
    __delay_us(20);
    GO_nDONE = 1;
    while(GO_nDONE);
    return (ADRESH << 8) | ADRESL;
}

//==================================================================
// TIMER1
//==================================================================

void Timer1_Init(void)
{
    T1CKPS0 = 0;
    T1CKPS1 = 0;
    TMR1CS  = 0;
    TMR1ON  = 0;
}

//==================================================================
// ULTRASONIC - TRIG=RA4, ECHO=RA5
//==================================================================

unsigned int GetDistance(void)
{
    unsigned int pulse_width = 0;
    unsigned int timeout     = 0;

    // Trigger pulse on RA4
    TRIGGER = 1;
    Delay_us(10);
    TRIGGER = 0;

    // Wait for ECHO (RA5) HIGH
    timeout = 0;
    while(!ECHO && timeout < 30000)
    {
        timeout++;
        Delay_us(1);
    }
    if(timeout >= 30000) return 999;

    // Measure pulse
    TMR1   = 0;
    TMR1ON = 1;

    timeout = 0;
    while(ECHO && timeout < 30000)
    {
        timeout++;
        Delay_us(1);
    }

    TMR1ON = 0;
    pulse_width = TMR1;

    return pulse_width / 58;
}

//==================================================================
// LCD
//==================================================================

void LCD_Init(void)
{
    TRISB0 = 0; TRISB2 = 0; TRISB3 = 0;
    TRISB4 = 0; TRISB5 = 0; TRISB6 = 0;
    Delay_ms(30);
    LCD_Cmd(0x02);
    LCD_Cmd(0x28);
    LCD_Cmd(0x0C);
    LCD_Cmd(0x01);
    LCD_Cmd(0x06);
    Delay_ms(2);
}

void LCD_Cmd(unsigned char cmd)
{
    LCD_D4 = (cmd >> 4) & 1;
    LCD_D5 = (cmd >> 5) & 1;
    LCD_D6 = (cmd >> 6) & 1;
    LCD_D7 = (cmd >> 7) & 1;
    LCD_RS = 0;
    LCD_EN = 1; Delay_us(1); LCD_EN = 0;
    LCD_D4 = cmd & 1;
    LCD_D5 = (cmd >> 1) & 1;
    LCD_D6 = (cmd >> 2) & 1;
    LCD_D7 = (cmd >> 3) & 1;
    LCD_EN = 1; Delay_us(1); LCD_EN = 0;
    Delay_ms(2);
}

void LCD_Data(unsigned char data)
{
    LCD_D4 = (data >> 4) & 1;
    LCD_D5 = (data >> 5) & 1;
    LCD_D6 = (data >> 6) & 1;
    LCD_D7 = (data >> 7) & 1;
    LCD_RS = 1;
    LCD_EN = 1; Delay_us(1); LCD_EN = 0;
    LCD_D4 = data & 1;
    LCD_D5 = (data >> 1) & 1;
    LCD_D6 = (data >> 2) & 1;
    LCD_D7 = (data >> 3) & 1;
    LCD_EN = 1; Delay_us(1); LCD_EN = 0;
    Delay_ms(2);
}

void LCD_String(const char *str)
{
    while(*str) LCD_Data(*str++);
}

void LCD_Clear(void)
{
    LCD_Cmd(0x01);
    Delay_ms(2);
}

void LCD_SetCursor(unsigned char row, unsigned char col)
{
    unsigned char address;
    if(row == 1) address = 0x80 + (col - 1);
    else         address = 0xC0 + (col - 1);
    LCD_Cmd(address);
}

//==================================================================
// DISPLAY UPDATE
//==================================================================

void UpdateDisplay(void)
{
    if(danger_score != last_score)
    {
        last_score = danger_score;
        LCD_Clear();
        LCD_SetCursor(1, 1);
        if(danger_score >= 70)      LCD_String("DANGER! STOP    ");
        else if(danger_score >= 40) LCD_String("WARNING!        ");
        else                        LCD_String("NORMAL          ");
        LCD_SetCursor(2, 1);
        sprintf(lcd_buffer, "Score:%03d%%", danger_score);
        LCD_String(lcd_buffer);
    }
}

//==================================================================
// MAIN
//==================================================================

void main(void)
{
    // PORTD: RD0, RD1, RD2 inputs (sensors)
    TRISD = 0x07;

    // PORTC: all outputs
    TRISC = 0x00;

    // PORTA:
    // 0x22 = 0b00100010
    // RA1 = 1 input  (LDR)
    // RA2 = 0 output (unused)
    // RA3 = 0 output (unused)
    // RA4 = 0 output (TRIG)
    // RA5 = 1 input  (ECHO)
    TRISA = 0x22;

    // All outputs OFF
    GREEN_LED  = 0;
    YELLOW_LED = 0;
    RED_LED    = 0;
    BUZZER     = 0;
    RELAY      = 0;
    DETERRENT  = 0;
    TRIGGER    = 0;

    LCD_Init();
    ADC_Init();
    Timer1_Init();

    // Startup message
    LCD_Clear();
    LCD_SetCursor(1, 1); LCD_String("Railway Safety");
    LCD_SetCursor(2, 1); LCD_String("Elephant System");
    Delay_ms(2000);
    LCD_Clear();
    LCD_SetCursor(1, 1); LCD_String("System Ready");
    Delay_ms(1000);
    LCD_Clear();

    //==============================================================
    // MAIN LOOP
    //==============================================================

    while(1)
    {
        unsigned int pir      = PIR;
        unsigned int vib      = VIBRATION;
        unsigned int ir       = IR_BEAM;
        unsigned int distance = GetDistance();
        unsigned int ldr      = ADC_Read();

        danger_score = 0;

        if(pir)            danger_score += 25;
        if(vib)            danger_score += 20;
        if(ir)             danger_score += 30;
        if(distance < 30)  danger_score += 25;  // 30cm threshold
        if(ldr > 700)      danger_score += 10;
        else if(ldr > 400) danger_score +=  5;

        if(danger_score > 100) danger_score = 100;

        if(danger_score >= 70)
        {
            GREEN_LED=0; YELLOW_LED=0; RED_LED=1;
            BUZZER=1; RELAY=1; DETERRENT=1;
        }
        else if(danger_score >= 40)
        {
            GREEN_LED=0; YELLOW_LED=1; RED_LED=0;
            BUZZER=1; RELAY=0; DETERRENT=0;
        }
        else
        {
            GREEN_LED=1; YELLOW_LED=0; RED_LED=0;
            BUZZER=0; RELAY=0; DETERRENT=0;
        }

        UpdateDisplay();
        Delay_ms(30);
    }
}