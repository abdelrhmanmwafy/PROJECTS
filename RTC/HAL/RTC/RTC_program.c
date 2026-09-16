/*
 * RTC_program.c
 *
 *  Created on: ???/???/????
 *      Author: Mega
 */


/*
 * RTC_program.c
 *
 * Created: 23/12/2025 02:53:59 م
 *  Author: Mega
 */
#include "RTC_interface.h"
#include "RTC_config.h"
#include "../../MCAL/TWI/TWI_Interface.h"
#include "../../BIT_MATH.h"
#include "../../STD_TYPES.h"



/* BCD conversion */
static u8 BCD2DEC(u8 b){ return ((b>>4)*10) + (b & 0x0F); }
static u8 DEC2BCD(u8 d){ return ((d/10)<<4) | (d%10); }

/* RTC Init */
void RTC_Init(void){
	TWI_voidMasterInit(0); // Master address 0
}

/* Set Time */
void RTC_SetTime(u8 h, u8 m, u8 s){
	TWI_voidWriteRegister(DS1307_ADDR, 0x00, DEC2BCD(s));
	TWI_voidWriteRegister(DS1307_ADDR, 0x01, DEC2BCD(m));
	TWI_voidWriteRegister(DS1307_ADDR, 0x02, DEC2BCD(h));
}

/* Set Date */
void RTC_SetDate(u8 d, u8 mo, u8 y){
	TWI_voidWriteRegister(DS1307_ADDR, 0x04, DEC2BCD(d));
	TWI_voidWriteRegister(DS1307_ADDR, 0x05, DEC2BCD(mo));
	TWI_voidWriteRegister(DS1307_ADDR, 0x06, DEC2BCD(y));
}

/* Read Time */
void RTC_ReadTime(void){
	sec  = BCD2DEC(TWI_u8ReadRegister(DS1307_ADDR, 0x00));
	min  = BCD2DEC(TWI_u8ReadRegister(DS1307_ADDR, 0x01));
	hrs  = BCD2DEC(TWI_u8ReadRegister(DS1307_ADDR, 0x02));
}

/* Read Date */
void RTC_ReadDate(void){
	date  = BCD2DEC(TWI_u8ReadRegister(DS1307_ADDR, 0x04));
	month = BCD2DEC(TWI_u8ReadRegister(DS1307_ADDR, 0x05));
	year  = BCD2DEC(TWI_u8ReadRegister(DS1307_ADDR, 0x06));
}
