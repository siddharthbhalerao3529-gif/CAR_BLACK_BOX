
#include <xc.h>
#include"i2c.h"

void init_i2c(void)
{
	/* Set SCL and SDA pins as inputs */
	TRISC3 = 1;
	TRISC4 = 1;
	/* Set I2C master mode */
	SSPCON1 = 0x28;

	SSPADD = 0x31;
	/* Use I2C levels, worked also with '0' */
	CKE = 0;
	/* Disable slew rate control  worked also with '0' */
	SMP = 1;
	/* Clear SSPIF interrupt flag */
	SSPIF = 0;
	/* Clear bus collision flag */
	BCLIF = 0;
}

void i2c_idle(void)
{
	while (!SSPIF);
	SSPIF = 0;
}

void i2c_ack(void)
{
	if (ACKSTAT)
	{
		/* Do debug print here if required */
	}
}

void i2c_start(void)
{
	SEN = 1;//start enabel present in sspcon2 register
	i2c_idle();//to check start condition is completely executed or not
}

void i2c_stop(void)
{
	PEN = 1;//PERGE ENEBEL SET TO 1 MEANS MC TAKE CARE
	i2c_idle();
}

void i2c_rep_start(void)
{
	RSEN = 1;
	i2c_idle();
}

void i2c_write(unsigned char data)
{
	SSPBUF = data;//WE NEED TO ADD DATA TO SSBUF
	i2c_idle();
}

void i2c_rx_mode(void)
{
	RCEN = 1;//RECEIVING ENEBEL BIT 
	i2c_idle();
}

void i2c_no_ack(void)
{
    //NOT USEING ANY ACKNOLEGMENT 
	ACKDT = 1;
	ACKEN = 1;
}

unsigned char i2c_read(void)
{
	i2c_rx_mode();
	i2c_no_ack();

	return SSPBUF;
}