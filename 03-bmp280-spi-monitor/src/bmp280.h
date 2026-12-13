/*! 
 * \file 			bmp280.h
 * \brief			Register access in peripheral, use bosch datasheet.
 */
 #ifndef BMP280_H
 #define BMP280_H
 
 #include <stdint.h>
 #include "stm32f4xx_gpio.h"
 
 /*!
  * \brief BMP280 registers
	*/
 
 
 /* DEFINE REGISTERS */
 #define BMP280_REGISTER_ID					((uint8_t)0xD0)
 #define BMP280_REGISTER_RESET			((uint8_t)0xE0)
 #define BMP280_REGISTER_STATUS			((uint8_t)0xF3)
 #define BMP280_REGISTER_CTRL_MEAS	((uint8_t)0xF4)
 #define BMP280_REGISTER_CONFIG			((uint8_t)0xF5)
 #define BMP280_REGISTER_PRESS_MSB	((uint8_t)0xF7)
 #define BMP280_REGISTER_PRESS_LSB	((uint8_t)0xF8)
 #define BMP280_REGISTER_PRESS_XLSB	((uint8_t)0xF9)
 #define BMP280_REGISTER_TEMP_MSB		((uint8_t)0xFA)
 #define BMP280_REGISTER_TEMP_LSB		((uint8_t)0xFB)
 #define BMP280_REGISTER_TEMP_XLSB	((uint8_t)0xFC)
 

 /* DEFINE COMPENSATION DATA */
 #define BMP280_REGISTER_DIG_T1_LSB					((uint8_t)0x88)
 #define BMP280_REGISTER_DIG_T1_MSB					((uint8_t)0x89)
 #define BMP280_REGISTER_DIG_T2_LSB					((uint8_t)0x8A)
 #define BMP280_REGISTER_DIG_T2_MSB					((uint8_t)0x8B)
 #define BMP280_REGISTER_DIG_T3_LSB					((uint8_t)0x8C)
 #define BMP280_REGISTER_DIG_T3_MSB					((uint8_t)0x8D)
 #define BMP280_REGISTER_DIG_P1_LSB					((uint8_t)0x8E)
 #define BMP280_REGISTER_DIG_P1_MSB					((uint8_t)0x8F)
 #define BMP280_REGISTER_DIG_P2_LSB					((uint8_t)0x90)
 #define BMP280_REGISTER_DIG_P2_MSB					((uint8_t)0x91)
 #define BMP280_REGISTER_DIG_P3_LSB					((uint8_t)0x92)
 #define BMP280_REGISTER_DIG_P3_MSB					((uint8_t)0x93)
 #define BMP280_REGISTER_DIG_P4_LSB					((uint8_t)0x94)
 #define BMP280_REGISTER_DIG_P4_MSB					((uint8_t)0x95)
 #define BMP280_REGISTER_DIG_P5_LSB					((uint8_t)0x96)
 #define BMP280_REGISTER_DIG_P5_MSB					((uint8_t)0x97)
 #define BMP280_REGISTER_DIG_P6_LSB					((uint8_t)0x98)
 #define BMP280_REGISTER_DIG_P6_MSB					((uint8_t)0x99)
 #define BMP280_REGISTER_DIG_P7_LSB					((uint8_t)0x9A)
 #define BMP280_REGISTER_DIG_P7_MSB					((uint8_t)0x9B)
 #define BMP280_REGISTER_DIG_P8_LSB					((uint8_t)0x9C)
 #define BMP280_REGISTER_DIG_P8_MSB					((uint8_t)0x9D)
 #define BMP280_REGISTER_DIG_P9_LSB					((uint8_t)0x9E)
 #define BMP280_REGISTER_DIG_P9_MSB					((uint8_t)0x9F)
 
 #define BMP280_CS_LOW()  (GPIOA->BSRR = (uint32_t)GPIO_Pin_8 << 16)
 #define BMP280_CS_HIGH() (GPIOA->BSRR = GPIO_Pin_8)
 
 /* Mode */
 #define NORMAL_MODE ((uint8_t)0x53)
 #define FORCED_MODE ((uint8_t)0x52)
 #define SLEEP_MODE  ((uint8_t)0x50)
 
 /* Filter Mode */
 #define FILTER_ON  ((uint8_t)0xAC)
 #define FILTER_OFF ((uint8_t)0x00)
 
 
 typedef struct{
	 uint16_t dig_t1;
	 int16_t dig_t2;
	 int16_t dig_t3;
	 
	 uint16_t dig_p1;
	 int16_t dig_p2;
	 int16_t dig_p3;
	 int16_t dig_p4;
	 int16_t dig_p5;
	 int16_t dig_p6;
	 int16_t dig_p7;
	 int16_t dig_p8;
	 int16_t dig_p9;
	 
 }compensation_data;
 
 typedef struct {
    int32_t  temperature; 
    uint32_t pressure;    
    float    height;      
} bmp280_measurement;
 
 void bmp280_init(); 
 void bmp280_config(uint8_t mode1, uint8_t mode2);
 void bmp280_write_reg(uint8_t reg, uint8_t data);
 uint8_t bmp280_read_reg(uint8_t reg);
 uint16_t bmp280_read_digs_u16(uint8_t lsb_reg); 
 int16_t bmp280_read_digs_s16(uint8_t lsb_reg);
 void bmp280_read_compensation(compensation_data*);
 void bmp280_read_raw(int32_t *adc_T, int32_t *adc_P);
 int32_t bmp280_compensate_temp(int32_t adc_T);
 uint32_t bmp280_compensate_press(int32_t adc_P);
 float bmp280_compute_height(uint32_t p_raw, float p0);
 bmp280_measurement bmp280_read_measurements(float p0_hpa);
 
 extern compensation_data bmp280_compensation;
 
 #endif