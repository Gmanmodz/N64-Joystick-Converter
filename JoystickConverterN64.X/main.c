/*
 * File:   main.c
 * Author: Gunnar
 *
 * Created on August 9, 2020, 11:43 AM
 */

#include "PICCONFIG.h"
#include "ADC.h"
#include "Nvm.h"
#include <xc.h>
#include <stdint.h>

uint8_t rotate_right[4] = {0b01,0b11,0b00,0b10};
uint8_t rotate_left[4] = {0b10,0b00,0b11,0b01};

//variable to hold the adc values
int16_t x = 0;
int16_t y = 0;
    
uint8_t SY_MIN = 125;
uint8_t SY_MAX = 125;
uint8_t SX_MIN = 125;
uint8_t SX_MAX = 125;

#define JOYSTICK_RANGE  90

#define N64MAXSTEPS 127+JOYSTICK_RANGE
#define N64MINSTEPS 127-JOYSTICK_RANGE

//eeprom calibration addresses
#define SX_MIN_EEPROM 0x00
#define SX_MAX_EEPROM 0x01
#define SY_MIN_EEPROM 0x02
#define SY_MAX_EEPROM 0x03

//analog gpio ports
#define R RC0
#define Z RC1

//#define SX_MIN 36
//#define SX_MAX 213
//#define SY_MIN 31
//#define SY_MAX 208
#define dead_zone 19

static int16_t Map(int x, int inMin, int inMax, int outMin, int outMax) {
    // Map a single value onto a different range
    return (int16_t)(((int32_t)(x - inMin) * (outMax - outMin)) / (inMax - inMin)) +outMin;
}

void PIC_SETUP(){
    
    CPUDOZEbits.IDLEN = 0;      //clear idle mode
    VREGCON = 0b00000011;       //low power sleep mode
    
    //IO setup
    TRISA = 0xFF;
    TRISC = 0xFF;
    ANSELA = 0;
    ANSELC = 0;
    ANSELAbits.ANSA4 = 1;  
    ANSELCbits.ANSC4 = 1;
    
    ODCONAbits.ODCA5 = 0;
    ODCONCbits.ODCC5 = 0;
    TRISAbits.TRISA5 = 0;
    TRISCbits.TRISC5 = 0;
    
    ODCONCbits.ODCC2 = 0;
    ODCONCbits.ODCC3 = 0;
    TRISCbits.TRISC2 = 0;
    TRISCbits.TRISC3 = 0;
}

int16_t get_y() {
    y = readADC(ADCRC4);   
    if(y < SY_MIN) y = SY_MIN;
    if(y > SY_MAX) y = SY_MAX;   
    y = Map(y, SY_MIN, SY_MAX, N64MINSTEPS, N64MAXSTEPS);    
    if( (y < (127 + dead_zone)) && (y > (127 - dead_zone)) ) y = 127;    
}

int16_t get_x() {
    x = readADC(ADCRA4);
    if(x < SX_MIN) x = SX_MIN;
    if(x > SX_MAX) x = SX_MAX;   
    x = Map(x, SX_MIN, SX_MAX, N64MINSTEPS, N64MAXSTEPS);   
    if( (x < (127 + dead_zone)) && (x > (127 - dead_zone)) ) x = 127;    
}

void joystick_calibration(){
    //stick calibration
    //enter calibration if Z and R are held down
    if(Z == 0 && R == 0){
        //wait for both Z and R to be released
        while(Z == 0 || R == 0) {
            CLRWDT(); 
        }
        
        //reset the values
        SY_MIN = 125;
        SY_MAX = 125;
        SX_MIN = 125;
        SX_MAX = 125;
        
        //stay in calibration until Z and R are pressed again
        while(Z == 1 || R == 1) {
            CLRWDT(); 

            y = readADC(ADCRC4); 
            x = readADC(ADCRA4);
            
            //find the min and max values
            if(y > SY_MAX) SY_MAX = y;
            if(y < SY_MIN) SY_MIN = y;
            if(x > SX_MAX) SX_MAX = x;
            if(x < SX_MIN) SX_MIN = x;       
        }  
        
        //write the new values to eeprom
        /*
        eepromWrite(SX_MIN_EEPROM, SX_MIN);
        eepromWrite(SX_MAX_EEPROM, SX_MAX);
        eepromWrite(SY_MIN_EEPROM, SY_MIN);
        eepromWrite(SY_MAX_EEPROM, SY_MAX);
        */
        //https://bitbuilt.net/forums/threads/n64-controller-module.6215/#post-73443
        eepromWrite(SX_MIN_EEPROM, SX_MIN);
        __delay_ms(5); //seems excessive with writes checking the WR bit, but this makes writing more stable
        eepromWrite(SX_MAX_EEPROM, SX_MAX);
        __delay_ms(5);
        eepromWrite(SY_MIN_EEPROM, SY_MIN);
        __delay_ms(5);
        eepromWrite(SY_MAX_EEPROM, SY_MAX);
        __delay_ms(5);
    }    
}

void main() {
	
	PIC_SETUP();
    
    joystick_calibration();
    
    //load the eeprom values 
    SX_MIN = eepromRead(SX_MIN_EEPROM);
    SX_MAX = eepromRead(SX_MAX_EEPROM);
    SY_MIN = eepromRead(SY_MIN_EEPROM);
    SY_MAX = eepromRead(SY_MAX_EEPROM);
    
    //initial joystick position
    get_y();
    get_x();
    
    int16_t x_prev = x;
    int16_t y_prev = y;
	
    //number of pulses to create
	int16_t x_steps = 0;
	int16_t y_steps = 0;
	
    //the digital output to the n64 controller
	uint8_t x_out = 0;
	uint8_t y_out = 0;
    
    LATAbits.LATA5 = y_out;
    LATCbits.LATC5 = y_out>>1;   
    LATCbits.LATC2 = x_out;
    LATCbits.LATC3 = x_out>>1;    
	
	while(1) {
        CLRWDT(); 
        
		//measure x and y adc
        get_y();
        get_x();
		
		x_steps = (int16_t) x - x_prev;
		y_steps = (int16_t) y - y_prev;

		x_prev = x;
		y_prev = y;

		while((x_steps != 0) || (y_steps != 0)) {
			if(x_steps > 0) {
				x_out = rotate_right[x_out];
				x_steps--;
			} else if(x_steps < 0) {
				x_out = rotate_left[x_out];
				x_steps++;
			}
			
			if(y_steps > 0) {
				y_out = rotate_right[y_out];
				y_steps--;
			} else if(y_steps < 0) {
				y_out = rotate_left[y_out];
				y_steps++;
			}		
			
			//set output
            LATAbits.LATA5 = y_out;
            LATCbits.LATC5 = y_out>>1;
            
            LATCbits.LATC2 = x_out;
            LATCbits.LATC3 = x_out>>1;
		}
	}
}