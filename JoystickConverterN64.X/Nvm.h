/* 
 * File:   Nvm.h
 */

#include <xc.h>

#ifndef NVM_H
#define	NVM_H

#ifdef	__cplusplus
extern "C" {
#endif

    char eepromRead(unsigned char address);
    void eepromWrite(unsigned char address, char data);
    void nvmUnlock();
    
#ifdef	__cplusplus
}
#endif

#endif	/* NVM_H */
