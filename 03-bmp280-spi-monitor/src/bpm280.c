#include "bmp280.h"
#include "spi_4_wire.h"
#include "bmp280.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx.h"

#include <stdint.h>
#include <math.h>

	
compensation_data bmp280_compensation;
int32_t temp_press;  
uint8_t id;

void bmp280_init(){
	
	/* Initialize CBS pin for BMP280 */
	
	GPIO_InitTypeDef GPIO_Init280;
	
	// GPIOA clock enable
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	
	GPIO_Init280.GPIO_Pin = GPIO_Pin_8;
	GPIO_Init280.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_Init280.GPIO_OType = GPIO_OType_PP;
	GPIO_Init280.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init280.GPIO_PuPd = GPIO_PuPd_NOPULL;
	
	GPIO_Init(GPIOA, &GPIO_Init280);
	
	// Initialize SPI protocol to communicate
	// Master = stm
	// Slave = bmp280
	spi2_init();
	
	// CSB idle high: BMP280 deselected 
	BMP280_CS_HIGH();
	
	id = bmp280_read_reg(BMP280_REGISTER_ID);
	
	// Configuration
	// Measurements
	// Filter IIR
	
	// callibration data
	bmp280_read_compensation(&bmp280_compensation);
}

void bmp280_write_reg(uint8_t reg, uint8_t data){
    BMP280_CS_LOW();						// Initiate SPI protocol
	
		// COMMUNICATING....
		// Send control byte   (0x7F = 0111 1111)
    spi2_transfer(reg & 0x7F);  // RW = MSB = bit7 = 0  write
    spi2_transfer(data);
	
		// Close SPI portocol
    BMP280_CS_HIGH();
}

uint8_t bmp280_read_reg(uint8_t reg){
    uint8_t requested_data;
	
    BMP280_CS_LOW();
		
		// (0x80 = 1000 0000) 
    spi2_transfer(reg | 0x80);  // RW = MSB = bit7 = 1  read
		// send zeros = dummys don't care
    requested_data = spi2_transfer(0x00);  // dummy byte 

		// Close SPI portocol
    BMP280_CS_HIGH();
	
    return requested_data;
}

void bmp280_config(uint8_t mode1, uint8_t mode2){
	
	bmp280_write_reg(BMP280_REGISTER_CTRL_MEAS, 0x00);
	
	/*
     * CONFIG register 0xF5.
     * 0x0C = filter coefficient 8.
     * 0xF5 = 101 011 (reserved bit)0
	   * t_sb = 101 = 1000ms 
     */
	bmp280_write_reg(BMP280_REGISTER_CONFIG, mode2);
	
	/*
    * CTRL_MEAS register 0xF4.
    * 0x53 = 010 100 11
    * osrs_t = 010 -> temp oversampling x2
    * osrs_p = 100 -> pressure oversampling x8
    * mode   = 11  -> normal mode
	  * 0xF4 -> 010 100 11
    */
	bmp280_write_reg(BMP280_REGISTER_CTRL_MEAS, mode1);   
}

uint16_t bmp280_read_digs_u16(uint8_t lsb_reg){
	
	uint8_t lsb = bmp280_read_reg(lsb_reg);
	uint8_t msb = bmp280_read_reg(lsb_reg + 1U);
	
	return (uint16_t)(((uint16_t)msb << 8) | lsb);
}

int16_t bmp280_read_digs_s16(uint8_t lsb_reg){
	
	return (int16_t)bmp280_read_digs_u16(lsb_reg);
}

 void bmp280_read_compensation(compensation_data* comp_struct){
	 
	 comp_struct->dig_t1 = bmp280_read_digs_u16(BMP280_REGISTER_DIG_T1_LSB);
	 comp_struct->dig_t2 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_T2_LSB);
	 comp_struct->dig_t3 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_T3_LSB);
	 
	 comp_struct->dig_p1 = bmp280_read_digs_u16(BMP280_REGISTER_DIG_P1_LSB);
	 comp_struct->dig_p2 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_P2_LSB);
	 comp_struct->dig_p3 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_P3_LSB);
	 comp_struct->dig_p4 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_P4_LSB);
	 comp_struct->dig_p5 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_P5_LSB);
	 comp_struct->dig_p6 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_P6_LSB);
	 comp_struct->dig_p7 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_P7_LSB);
	 comp_struct->dig_p8 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_P8_LSB);
	 comp_struct->dig_p9 = bmp280_read_digs_s16(BMP280_REGISTER_DIG_P9_LSB);
}
// BURST READ
void bmp280_read_raw(int32_t *adc_T, int32_t *adc_P)
{
	
  uint8_t raw_data[6];
	
	BMP280_CS_LOW();

	spi2_transfer(BMP280_REGISTER_PRESS_MSB | 0x80);
	
	for(int i=0; i<6; i++)
		raw_data[i] = spi2_transfer(0x00);
	
	BMP280_CS_HIGH();
	
  *adc_P = ((int32_t)raw_data[0] << 12) |
           ((int32_t)raw_data[1] << 4)  |
           ((int32_t)raw_data[2] >> 4);

  *adc_T = ((int32_t)raw_data[3] << 12) |
           ((int32_t)raw_data[4] << 4)  |
           ((int32_t)raw_data[5] >> 4);
}

int32_t bmp280_compensate_temp(int32_t adc_T){

	int32_t var1, var2, T;
	
	var1 = ((((adc_T>>3) - (((int32_t)bmp280_compensation.dig_t1)<<1)) * ((int32_t)bmp280_compensation.dig_t2))) >> 11;
	var2 = (((((adc_T>>4) - ((int32_t)bmp280_compensation.dig_t1)) * 
					((adc_T>>4) - ((int32_t)bmp280_compensation.dig_t1)))>>12) * 
					((int32_t)bmp280_compensation.dig_t3))>>14;
	
	temp_press = var1 + var2;
	T = (temp_press * 5 + 128) >> 8;
	return T;
}

uint32_t bmp280_compensate_press(int32_t adc_P){
	
	int64_t var1, var2, p;
	
	var1 = ((int64_t)temp_press) - 128000;
	var2 = var1 * var1 * ((int64_t)bmp280_compensation.dig_p6);
	var2 = var2 + (var1*((int64_t)bmp280_compensation.dig_p5) << 17);
	var2 = var2 + (((int64_t)bmp280_compensation.dig_p4) << 35);
	var1 = ((var1 * var1 *(int64_t)bmp280_compensation.dig_p3) >> 8) 
					+ ((var1 * (int64_t)bmp280_compensation.dig_p2) << 12);
	var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)bmp280_compensation.dig_p1) >> 33;
	
	if (var1 == 0){
		
		return 0; // avoid exception caused by deviding zero 
	}
	
	p = 1048576 - adc_P;
	p = (((p<<31) - var2) * 3125) / var1;
	var1 = (((int64_t)bmp280_compensation.dig_p9) * (p>>13) * (p>>13)) >> 25;
	var2 = (((int64_t)bmp280_compensation.dig_p8) * p) >>19;
	p = ((p + var1 + var2) >> 8) + (((int64_t)bmp280_compensation.dig_p7) << 4);
	
	return (uint32_t)p;
}
	
float bmp280_compute_height(uint32_t p_raw, float p0_hpa){
	
    float p_hpa = p_raw / 25600.0f; // Q24.8 format --> hPa
    float h = 44330.0f * (1.0f - powf(p_hpa / p0_hpa, 1.0f / 5.255f));
	
    return h;
}

bmp280_measurement bmp280_read_measurements(float p0_hpa){

	bmp280_measurement res;
	int32_t adc_T, adc_P;
	
	bmp280_read_raw(&adc_T, &adc_P);
	
  res.temperature = bmp280_compensate_temp(adc_T);	
  res.pressure    = bmp280_compensate_press(adc_P);	
  res.height      = bmp280_compute_height(res.pressure, p0_hpa);
	
  return res;
}


