/*
 * TWI_Interface.h
 *
 *  Created on: Nov 16, 2023
 *      Author: Adel
 */

#ifndef TWI_INTERFACE_H_
#define TWI_INTERFACE_H_

void TWI_voidMasterInit(u8 Copy_MasterAddress);

void TWI_voidSlaveInit(u8 Copy_SlaveAddress);

void TWI_voidStartCondition();
void TWI_voidInit(void); // ???? ?????? ???????

void TWI_voidSendSlaveAddressWithWrite(u8 Copy_u8SlaveAddress);

void TWI_voidSendSlaveAddressWithRead(u8 Copy_u8SlaveAddress);
void TWI_voidSendData(u8 Copy_u8Data);

u8   TWI_u8ReceiveData(u8 Copy_u8Ack);

void TWI_voidStopCondition();

void TWI_voidWriteRegister(u8 SlaveAddr, u8 RegAddr, u8 Data);
u8 TWI_u8ReadRegister(u8 SlaveAddr, u8 RegAddr);
#endif /* TWI_INTERFACE_H_ */
