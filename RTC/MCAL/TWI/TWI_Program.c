/*
 * TWI_Program.c - RTC Compatible for ATmega32
 */

#include "../../LIBS/BIT_MATH.h"
#include "../../LIBS/STD_TYPES.h"
#include "TWI_Register.h"
#include "TWI_Interface.h"

/* Initialize TWI as Master */
void TWI_voidMasterInit(u8 Copy_MasterAddress)
{
    TWBR = 12;  // Bit rate
    CLR_BIT(TWSR,TWSR_TWPS0);
    CLR_BIT(TWSR,TWSR_TWPS1);

    TWAR = Copy_MasterAddress<<1;  // Master address

    SET_BIT(TWCR,TWCR_TWEN);       // Enable TWI
}

/* Start condition */
void TWI_voidStartCondition()
{
    TWCR = (1<<TWCR_TWSTA) | (1<<TWCR_TWEN) | (1<<TWCR_TWINT);
    while(!(TWCR & (1<<TWCR_TWINT)));
}

/* Send slave address with Write */
void TWI_voidSendSlaveAddressWithWrite(u8 Copy_u8SlaveAddress)
{
    TWDR = Copy_u8SlaveAddress<<1;  // LSB=0 -> Write
    CLR_BIT(TWDR,0);
    TWCR = (1<<TWCR_TWINT) | (1<<TWCR_TWEN);
    while(!(TWCR & (1<<TWCR_TWINT)));
}

/* Send slave address with Read */
void TWI_voidSendSlaveAddressWithRead(u8 Copy_u8SlaveAddress)
{
    TWDR = (Copy_u8SlaveAddress<<1) | 1; // LSB=1 -> Read
    TWCR = (1<<TWCR_TWINT) | (1<<TWCR_TWEN);
    while(!(TWCR & (1<<TWCR_TWINT)));
}

/* Send Data */
void TWI_voidSendData(u8 Copy_u8Data)
{
    TWDR = Copy_u8Data;
    TWCR = (1<<TWCR_TWINT) | (1<<TWCR_TWEN);
    while(!(TWCR & (1<<TWCR_TWINT)));
}

/* Receive Data */
u8 TWI_u8ReceiveData(u8 ack)
{
    if(ack)
        TWCR = (1<<TWCR_TWINT) | (1<<TWCR_TWEN) | (1<<TWCR_TWEA); // ACK after byte
    else
        TWCR = (1<<TWCR_TWINT) | (1<<TWCR_TWEN);                  // NACK last byte

    while(!(TWCR & (1<<TWCR_TWINT)));
    return TWDR;
}

/* Stop condition */
void TWI_voidStopCondition()
{
    TWCR = (1<<TWCR_TWSTO) | (1<<TWCR_TWINT) | (1<<TWCR_TWEN);
    while(TWCR & (1<<TWCR_TWSTO)); // Wait until stop is transmitted
}

/* Write single register */
void TWI_voidWriteRegister(u8 SlaveAddr, u8 RegAddr, u8 Data)
{
    TWI_voidStartCondition();
    TWI_voidSendSlaveAddressWithWrite(SlaveAddr);
    TWI_voidSendData(RegAddr);
    TWI_voidSendData(Data);
    TWI_voidStopCondition();
}

/* Read single register */
u8 TWI_u8ReadRegister(u8 SlaveAddr, u8 RegAddr)
{
    u8 LocalData;

    TWI_voidStartCondition();
    TWI_voidSendSlaveAddressWithWrite(SlaveAddr);
    TWI_voidSendData(RegAddr);

    TWI_voidStartCondition();  // Repeated start
    TWI_voidSendSlaveAddressWithRead(SlaveAddr);

    LocalData = TWI_u8ReceiveData(0); // NACK after last byte
    TWI_voidStopCondition();

    return LocalData;
}
void TWI_voidInit(void){
	TWI_voidMasterInit(0x01); // ????? ????? ??????? 0x01
}
