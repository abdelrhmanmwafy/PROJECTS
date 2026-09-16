#define F_CPU 8000000UL
#include <util/delay.h>

/* MCAL */
#include "LIB/STD_TYPES.h"
#include "LIB/BIT_MATH.h"
#include "MCAL/DIO/DIO_interface.h"
#include "MCAL/TWI/TWI_Interface.h"

/* HAL */
#include "HAL/CLCD/CLCD_interface.h"
#include "HAL/RTC/RTC_interface.h"
#include "HAL/EEPROM/EEPROM_Interface.h"

/* Buttons */
#define BTN_PORT    DIO_PORTA
#define BTN_MODE    DIO_PIN0
#define BTN_EDIT    DIO_PIN1
#define BTN_SET     DIO_PIN2
#define BTN_UP      DIO_PIN3
#define BTN_DOWN    DIO_PIN4

/* Buzzer */
#define BUZZER_PORT DIO_PORTB
#define BUZZER      DIO_PIN0

/* Modes */
#define MODE_TIME      0
#define MODE_DATE      1
#define MODE_ALARM     2
#define MODE_STOPWATCH 3
#define MODE_COUNTDOWN 4
#define MODE_MAX       5

/* Global Variables */
u8 hrs=0, min=0, sec=0;
u8 date=1, month=1, year=25;

u8 alarm_hrs=7, alarm_min=30, alarm_enabled=0;
u16 stopwatch_sec=0; u8 stopwatch_run=0;
u32 countdown_sec=60; u8 countdown_run=0;
u8 buzzer_on = 0;
u8 alarm_triggered = 0;
u8 mode=MODE_TIME;
u8 field=0;

/* EEPROM Addresses */
#define EEPROM_ALARM_H        0
#define EEPROM_ALARM_M        1
#define EEPROM_ALARM_EN       2
#define EEPROM_COUNTDOWN_B0   3
#define EEPROM_COUNTDOWN_B1   4
#define EEPROM_COUNTDOWN_B2   5
#define EEPROM_COUNTDOWN_B3   6
#define EEPROM_STOPWATCH_L    7
#define EEPROM_STOPWATCH_H    8

/* Button funct*/
u8 Btn(u8 p){
	if(DIO_u8GetPinValue(BTN_PORT, p) == DIO_LOW){
		_delay_ms(30);

			// ????? ????? ??? ????? ??? ?? ??
			if(buzzer_on){
				DIO_voidSetPinValue(BUZZER_PORT, BUZZER, DIO_LOW);
				buzzer_on = 0;
				alarm_triggered = 0;
			}

			while(DIO_u8GetPinValue(BTN_PORT, p) == DIO_LOW);
			_delay_ms(10);
			return 1;

	}
	return 0;
}

/* Display functions*/
void Show_Time(void){
	CLCD_voidSetPosition(CLCD_ROW_1,1);
	CLCD_voidSendString((u8*)"Time          ");
	CLCD_voidSetPosition(CLCD_ROW_2,3);
	CLCD_voidSend2Digits(hrs);
	CLCD_voidSendData(':');
	CLCD_voidSend2Digits(min);
	CLCD_voidSendData(':');
	CLCD_voidSend2Digits(sec);


	}


void Show_Date(void){
	CLCD_voidSetPosition(CLCD_ROW_1,1);
	CLCD_voidSendString((u8*)"Date          ");
	CLCD_voidSetPosition(CLCD_ROW_2,2);
	CLCD_voidSend2Digits(date);
	CLCD_voidSendData('/');
	CLCD_voidSend2Digits(month);
	CLCD_voidSendString((u8*)"/20");
	CLCD_voidSend2Digits(year);
}

void Show_Alarm(void){
	CLCD_voidSetPosition(CLCD_ROW_1,1);
	CLCD_voidSendString((u8*)"Alarm         ");
	CLCD_voidSetPosition(CLCD_ROW_2,3);
	CLCD_voidSend2Digits(alarm_hrs);
	CLCD_voidSendData(':');
	CLCD_voidSend2Digits(alarm_min);
	if(alarm_enabled)
	CLCD_voidSendString((u8*)"  ON ");
	else
	CLCD_voidSendString((u8*)" OFF ");
}

void Show_Stopwatch(void){
	u8 m=stopwatch_sec/60, s=stopwatch_sec%60;
	CLCD_voidSetPosition(CLCD_ROW_1,1);
	CLCD_voidSendString((u8*)"Stopwatch     ");
	CLCD_voidSetPosition(CLCD_ROW_2,3);
	CLCD_voidSend2Digits(m);
	CLCD_voidSendData(':');
	CLCD_voidSend2Digits(s);
	if(stopwatch_run)
	CLCD_voidSendString((u8*)" RUN ");
	else
	CLCD_voidSendString((u8*)" STOP");
}

void Show_Countdown(void){
	u8 h = countdown_sec / 3600;
	u8 m = (countdown_sec % 3600) / 60;
	u8 s = countdown_sec % 60;

	CLCD_voidSetPosition(CLCD_ROW_1,1);
	CLCD_voidSendString((u8*)"Countdown     ");

	CLCD_voidSetPosition(CLCD_ROW_2,1);
	CLCD_voidSend2Digits(h);
	CLCD_voidSendData(':');
	CLCD_voidSend2Digits(m);
	CLCD_voidSendData(':');
	CLCD_voidSend2Digits(s);

	if(countdown_run)
	CLCD_voidSendString((u8*)" RUN ");
	else if(buzzer_on && countdown_sec == 0)
	CLCD_voidSendString((u8*)" END!");
	else
	CLCD_voidSendString((u8*)" STOP");
}

/* Edit Function*/
void Edit_Time(void){
	u8 t_hrs=hrs, t_min=min, t_sec=sec, blink=0, blink_timer=0;
	field=0;
	CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);

	while(1){
		blink_timer++;
		if(blink_timer>=5){
			blink=!blink;
			blink_timer=0;
		}

		CLCD_voidSetPosition(CLCD_ROW_1,1);
		CLCD_voidSendString((u8*)"Edit Time     ");

		CLCD_voidSetPosition(CLCD_ROW_2,3);
		if(field==0 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(t_hrs);
		CLCD_voidSendData(':');

		if(field==1 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(t_min);
		CLCD_voidSendData(':');

		if(field==2 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(t_sec);

		if(Btn(BTN_UP)){
			if(field==0) t_hrs=(t_hrs+1)%24;
			else if(field==1) t_min=(t_min+1)%60;
			else t_sec=(t_sec+1)%60;
		}
		if(Btn(BTN_DOWN)){
			if(field==0) t_hrs=t_hrs==0?23:t_hrs-1;
			else if(field==1) t_min=t_min==0?59:t_min-1;
			else t_sec=t_sec==0?59:t_sec-1;
		}
		if(Btn(BTN_SET)){
			RTC_SetTime(t_hrs,t_min,t_sec);
			hrs=t_hrs; min=t_min; sec=t_sec;
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
			break;
		}
		if(Btn(BTN_EDIT)) field=(field+1)%3;
		if(Btn(BTN_MODE)){
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
			break;
		}
		_delay_ms(100);
	}
}

void Edit_Date(void){
	u8 t_date=date, t_month=month, t_year=year, blink=0, blink_timer=0;
	field=0;
	CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);

	while(1){
		blink_timer++;
		if(blink_timer>=5){
			blink=!blink;
			blink_timer=0;
		}

		CLCD_voidSetPosition(CLCD_ROW_1,1);
		CLCD_voidSendString((u8*)"Edit Date     ");

		CLCD_voidSetPosition(CLCD_ROW_2,2);
		if(field==0 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(t_date);
		CLCD_voidSendData('/');

		if(field==1 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(t_month);
		CLCD_voidSendString((u8*)"/20");

		if(field==2 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(t_year);

		if(Btn(BTN_UP)){
			if(field==0){
				t_date++;
				if(t_date>31) t_date=1;
			}
			else if(field==1){
				t_month++;
				if(t_month>12) t_month=1;
			}
			else{
				t_year=(t_year+1)%100;
			}
		}
		if(Btn(BTN_DOWN)){
			if(field==0){
				if(t_date==1) t_date=31;
				else t_date--;
			}
			else if(field==1){
				if(t_month==1) t_month=12;
				else t_month--;
			}
			else{
				if(t_year==0) t_year=99;
				else t_year--;
			}
		}
		if(Btn(BTN_SET)){
			RTC_SetDate(t_date,t_month,t_year);
			date=t_date; month=t_month; year=t_year;
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
			break;
		}
		if(Btn(BTN_EDIT)) field=(field+1)%3;
		if(Btn(BTN_MODE)){
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
			break;
		}
		_delay_ms(100);
	}
}

void Edit_Alarm(void){
	u8 t_hrs = alarm_hrs;
	u8 t_min = alarm_min;
	u8 t_en  = alarm_enabled;
	u8 blink = 0, blink_timer = 0;
	field = 0;
	CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);

	while(1){
		blink_timer++;
		if(blink_timer >= 5){
			blink = !blink;
			blink_timer = 0;
		}

		CLCD_voidSetPosition(CLCD_ROW_1,1);
		CLCD_voidSendString((u8*)"Edit Alarm    ");

		CLCD_voidSetPosition(CLCD_ROW_2,3);

		if(field==0 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(t_hrs);

		CLCD_voidSendData(':');

		if(field==1 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(t_min);

		if(field==2 && blink)
		CLCD_voidSendString((u8*)"    ");
		else
		CLCD_voidSendString(t_en ? (u8*)" ON " : (u8*)" OFF");

		if(Btn(BTN_UP)){
			if(field==0) t_hrs = (t_hrs + 1) % 24;
			else if(field==1) t_min = (t_min + 1) % 60;
			else t_en ^= 1;
		}

		if(Btn(BTN_DOWN)){
			if(field==0) t_hrs = (t_hrs == 0) ? 23 : t_hrs - 1;
			else if(field==1) t_min = (t_min == 0) ? 59 : t_min - 1;
			else t_en ^= 1;
		}

		if(Btn(BTN_SET)){
			alarm_hrs = t_hrs;
			alarm_min = t_min;
			alarm_enabled = t_en;

			EEPROM_voidWriteByte(EEPROM_ALARM_H, alarm_hrs, EEPROM_DEVICE1);
			EEPROM_voidWriteByte(EEPROM_ALARM_M, alarm_min, EEPROM_DEVICE1);
			EEPROM_voidWriteByte(EEPROM_ALARM_EN, alarm_enabled, EEPROM_DEVICE1);
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
			break;
		}

		if(Btn(BTN_EDIT)) field = (field + 1) % 3;
		if(Btn(BTN_MODE)){
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
			break;
		}

		_delay_ms(100);
	}
}

void Edit_Countdown(void){
	u32 temp = countdown_sec;
	u8 field = 0;
	u8 blink = 0, blink_timer = 0;
	countdown_run = 0;
	DIO_voidSetPinValue(BUZZER_PORT, BUZZER, DIO_LOW);
	buzzer_on = 0;
	CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);

	while(1){
		blink_timer++;
		if(blink_timer >= 5){
			blink = !blink;
			blink_timer=0;
		}

		u8 h = temp / 3600;
		u8 m = (temp % 3600) / 60;
		u8 s = temp % 60;

		CLCD_voidSetPosition(CLCD_ROW_1,1);
		CLCD_voidSendString((u8*)"Set Countdown ");

		CLCD_voidSetPosition(CLCD_ROW_2,1);
		if(field==0 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(h);
		CLCD_voidSendData(':');

		if(field==1 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(m);
		CLCD_voidSendData(':');

		if(field==2 && blink)
		CLCD_voidSendString((u8*)"  ");
		else
		CLCD_voidSend2Digits(s);

		if(Btn(BTN_UP)){
			if(field==0) h=(h+1)%24;

			else if(field==1) m=(m+1)%60;
			else s=(s+1)%60;
			temp = (u32)h*3600 + (u32)m*60 + (u32)s;
		}

		if(Btn(BTN_DOWN)){
			if(field==0) h=h==0?23:h-1;
			else if(field==1) m=m==0?59:m-1;
			else s=s==0?59:s-1;
			temp = (u32)h*3600 + (u32)m*60 + (u32)s;
		}

		if(Btn(BTN_EDIT)) field=(field+1)%3;

		if(Btn(BTN_SET)){
			countdown_sec = temp;
			countdown_run=1;
			// ??? 32 ?? (4 ????) ?? EEPROM
			EEPROM_voidWriteByte(EEPROM_COUNTDOWN_B0, (u8)(countdown_sec & 0xFF), EEPROM_DEVICE1);
			EEPROM_voidWriteByte(EEPROM_COUNTDOWN_B1, (u8)((countdown_sec >> 8) & 0xFF), EEPROM_DEVICE1);
			EEPROM_voidWriteByte(EEPROM_COUNTDOWN_B2, (u8)((countdown_sec >> 16) & 0xFF), EEPROM_DEVICE1);
			EEPROM_voidWriteByte(EEPROM_COUNTDOWN_B3, (u8)((countdown_sec >> 24) & 0xFF), EEPROM_DEVICE1);
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
			break;
		}

		if(Btn(BTN_MODE)){
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
			break;
		}

		_delay_ms(50);
	}
}

/*------------------- Buzzer Control Function -------------------*/
void Activate_Buzzer(void){
	DIO_voidSetPinValue(BUZZER_PORT, BUZZER, DIO_HIGH);
	buzzer_on = 1;
}

void Deactivate_Buzzer(void){
	DIO_voidSetPinValue(BUZZER_PORT, BUZZER, DIO_LOW);
	buzzer_on = 0;
	alarm_triggered = 0;
}

/*------------------- Main -------------------*/
int main(void){
	DIO_voidSetPortDirection(BTN_PORT, DIO_INPUT);
	DIO_voidSetPortValue(BTN_PORT, 0xFF);

	DIO_voidSetPinDirection(BUZZER_PORT, BUZZER, DIO_OUTPUT);
	DIO_voidSetPinValue(BUZZER_PORT, BUZZER, DIO_LOW);

	TWI_voidMasterInit(0x00);
	RTC_Init();
	CLCD_voidInit();
	_delay_ms(50);

	// ????? ????? ?? EEPROM
	alarm_hrs    = EEPROM_u8ReadByte(EEPROM_ALARM_H, EEPROM_DEVICE1);
	alarm_min    = EEPROM_u8ReadByte(EEPROM_ALARM_M, EEPROM_DEVICE1);
	alarm_enabled= EEPROM_u8ReadByte(EEPROM_ALARM_EN, EEPROM_DEVICE1);

	// ????? 32 ?? ?? EEPROM ???? ????????
	countdown_sec = EEPROM_u8ReadByte(EEPROM_COUNTDOWN_B0, EEPROM_DEVICE1);
	countdown_sec |= ((u32)EEPROM_u8ReadByte(EEPROM_COUNTDOWN_B1, EEPROM_DEVICE1)) << 8;
	countdown_sec |= ((u32)EEPROM_u8ReadByte(EEPROM_COUNTDOWN_B2, EEPROM_DEVICE1)) << 16;
	countdown_sec |= ((u32)EEPROM_u8ReadByte(EEPROM_COUNTDOWN_B3, EEPROM_DEVICE1)) << 24;

	stopwatch_sec = EEPROM_u8ReadByte(EEPROM_STOPWATCH_L, EEPROM_DEVICE1);
	stopwatch_sec |= ((u16)EEPROM_u8ReadByte(EEPROM_STOPWATCH_H, EEPROM_DEVICE1)) << 8;

	// ?????? ?? ??? ????? ????????
	if(alarm_hrs > 23) alarm_hrs = 0;
	if(alarm_min > 59) alarm_min = 0;
	if(alarm_enabled > 1) alarm_enabled = 0;
	if(countdown_sec > 86399) countdown_sec = 60;
	if(stopwatch_sec > 5999) stopwatch_sec = 0;

	u8 sec_counter = 0;

	while(1){
		// ????? ????? ???????? ?? RTC
		RTC_ReadTime();
		RTC_ReadDate();

		// ?? ????? ?????
		if(Btn(BTN_MODE)){
			mode=(mode+1)%MODE_MAX;
			CLCD_voidSendCommand(CLCD_CLEAR_COMMAND);
		}

		// ??? ????? ??????
		switch(mode){
			case MODE_TIME:
			Show_Time();
			if(Btn(BTN_EDIT))
			Edit_Time();
			break;

			case MODE_DATE:
			Show_Date();
			if(Btn(BTN_EDIT)) Edit_Date();
			break;

			case MODE_ALARM:
			Show_Alarm();
			if(Btn(BTN_EDIT)) Edit_Alarm();
			break;

			case MODE_STOPWATCH:
			Show_Stopwatch();
			if(Btn(BTN_UP)){
				stopwatch_run = 1;
			}
			if(Btn(BTN_DOWN)){
				stopwatch_run = 0;
			}
			if(Btn(BTN_SET)){
				stopwatch_sec=0;
				stopwatch_run=0;
				EEPROM_voidWriteByte(EEPROM_STOPWATCH_L, 0, EEPROM_DEVICE1);
				EEPROM_voidWriteByte(EEPROM_STOPWATCH_H, 0, EEPROM_DEVICE1);
			}
			break;

			case MODE_COUNTDOWN:
			Show_Countdown();
			if(Btn(BTN_UP)){
				countdown_run=1;
			}
			if(Btn(BTN_DOWN)){
				countdown_run=0;
				if(countdown_sec == 0){
					// ????? ????? ?????? ??? ????? ??? DOWN ??? ????????
					countdown_sec = 60;
				}
			}
			if(Btn(BTN_EDIT)){
				Edit_Countdown();
			}
			break;
		}

		// ????? ???????? ?? ?????
		sec_counter++;
		if(sec_counter >= 10){
			sec_counter = 0;

			// ????? Stopwatch
			if(stopwatch_run){
				stopwatch_sec++;
				if(stopwatch_sec > 5999) stopwatch_sec = 0;
				if(stopwatch_sec % 10 == 0){
					EEPROM_voidWriteByte(EEPROM_STOPWATCH_L, (u8)(stopwatch_sec & 0xFF), EEPROM_DEVICE1);
					EEPROM_voidWriteByte(EEPROM_STOPWATCH_H, (u8)(stopwatch_sec >> 8), EEPROM_DEVICE1);
				}
			}

			// ????? Countdown
			if(countdown_run && countdown_sec>0){
				countdown_sec--;

				// ????? ????? ??? ?????? ????
				if(countdown_sec==0){
					Activate_Buzzer();
					countdown_run=0;
				}
			}
		}

		if(alarm_enabled && hrs==alarm_hrs && min==alarm_min && sec==0 && !alarm_triggered){
			Activate_Buzzer();
			alarm_triggered = 1;
		}

		if(alarm_triggered && (hrs!=alarm_hrs || min!=alarm_min)){
			alarm_triggered = 0;
		}

		_delay_ms(100);
	}
}
