// RTC_interface.h
#ifndef RTC_INTERFACE_H_
#define RTC_INTERFACE_H_

#include "../../STD_TYPES.h"

extern u8 sec, min, hrs;
extern u8 date, month, year;

void RTC_Init(void);
void RTC_SetTime(u8 h, u8 m, u8 s);
void RTC_SetDate(u8 d, u8 mo, u8 y);
void RTC_ReadTime(void);
void RTC_ReadDate(void);

#endif
