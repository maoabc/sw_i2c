#ifndef _SW_I2C_H_
#define _SW_I2C_H_

#include <stddef.h>
#include <stdint.h>

#define TRUE 1
#define FALSE 0


#define SW_I2C_WAIT_TIME    10 // 10us 100kHz


#define I2C_READ            0x01
#define READ_CMD            1
#define WRITE_CMD           0

typedef enum {
    HAL_IO_OPT_SET_SDA_LOW = 0,
    HAL_IO_OPT_SET_SDA_HIGH,
    HAL_IO_OPT_SET_SCL_LOW,
    HAL_IO_OPT_SET_SCL_HIGH,
    HAL_IO_OPT_SET_SDA_INPUT,
    HAL_IO_OPT_SET_SDA_OUTPUT,
    HAL_IO_OPT_SET_SCL_INPUT,
    HAL_IO_OPT_SET_SCL_OUTPUT,
    HAL_IO_OPT_GET_SDA_LEVEL,
    HAL_IO_OPT_GET_SCL_LEVEL,
} hal_io_opt;

typedef struct sw_i2c_s {
    int (*hal_init)(void);

    int (*hal_io_ctl)(hal_io_opt opt);

    void (*hal_delay_us)(uint32_t us);
} sw_i2c_t;


/* functions */
void sw_i2c_init(sw_i2c_t *d);

uint8_t
sw_i2c_read_8addr(sw_i2c_t *d, uint8_t slave_addr, uint8_t reg_addr, uint8_t *buf, uint8_t len);

uint8_t
sw_i2c_read_16addr(sw_i2c_t *d, uint8_t slave_addr, uint16_t reg_addr, uint8_t *buf, uint8_t len);

uint8_t sw_i2c_write_8addr(sw_i2c_t *d, uint8_t slave_addr, uint8_t reg_addr, const uint8_t *buf,
                           uint8_t len);

uint8_t
sw_i2c_write_16addr(sw_i2c_t *d, uint8_t slave_addr, uint16_t reg_addr, uint8_t *buf, uint8_t len);

uint8_t sw_i2c_check_slave_addr(sw_i2c_t *d, uint8_t slave_addr);


#endif  /* _SW_I2C_H_ */
