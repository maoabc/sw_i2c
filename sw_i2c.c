#include <stdlib.h>

#include "sw_i2c.h"

#define I2C_READ 0x01
#define READ_CMD 1
#define WRITE_CMD 0

#define SCL_HIGH(_d) (_d)->hal_io_ctl(HAL_IO_OPT_SET_SCL_HIGH)
#define SCL_LOW(_d) (_d)->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW)

#define SDA_HIGH(_d) (_d)->hal_io_ctl(HAL_IO_OPT_SET_SDA_HIGH)
#define SDA_LOW(_d) (_d)->hal_io_ctl(HAL_IO_OPT_SET_SDA_LOW)

#define SET_SDA_INPUT(_d) (_d)->hal_io_ctl(HAL_IO_OPT_SET_SDA_INPUT);
#define SET_SDA_OUTPUT(_d) (_d)->hal_io_ctl(HAL_IO_OPT_SET_SDA_OUTPUT);

#define SDA_READ_VAL(_d) (_d)->hal_io_ctl(HAL_IO_OPT_GET_SDA_LEVEL)

#define SDA_WRITE_VAL(_d, _v)                                                  \
  do {                                                                         \
    if ((_v)) {                                                                \
      SDA_HIGH(_d);                                                            \
    } else {                                                                   \
      SDA_LOW(_d);                                                             \
    }                                                                          \
  } while (0)

#define DELAY_US(_d, _us) (_d)->hal_delay_us(_us)

#define I2C_CLK_DATA_OUT(_d)                                                   \
  do {                                                                         \
    SCL_HIGH(_d);                                                              \
    DELAY_US(_d, SW_I2C_WAIT_TIME);                                            \
    SCL_LOW(_d);                                                               \
  } while (0)

#define I2C_PORT_INIT(_d)                                                      \
  do {                                                                         \
    SDA_HIGH(_d);                                                              \
    SCL_HIGH(_d);                                                              \
  } while (0)

// sw_i2c 初始化
void sw_i2c_init(sw_i2c_t *d) { d->hal_init(); }

static void i2c_start_condition(const sw_i2c_t *d) {
  SDA_HIGH(d);
  SCL_HIGH(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
  SDA_LOW(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
  SCL_LOW(d);
  DELAY_US(d, SW_I2C_WAIT_TIME << 1);
}

static void i2c_stop_condition(const sw_i2c_t *d) {
  SDA_LOW(d);
  SCL_HIGH(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
  SDA_HIGH(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
}

static uint8_t i2c_check_ack(const sw_i2c_t *d) {
  uint8_t ack;
  int i;
  unsigned int temp;
  SET_SDA_INPUT(d);
  SCL_HIGH(d);
  ack = 0;
  DELAY_US(d, SW_I2C_WAIT_TIME);
  for (i = 10; i > 0; i--) {
    temp = !(SDA_READ_VAL(d));
    if (temp) {
      ack = 1;
      break;
    }
  }
  SCL_LOW(d);
  SET_SDA_OUTPUT(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
  return ack;
}

static void i2c_check_not_ack(const sw_i2c_t *d) {
  SET_SDA_INPUT(d);
  I2C_CLK_DATA_OUT(d);
  SET_SDA_OUTPUT(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
}

static void i2c_slave_address(const sw_i2c_t *d, uint8_t slave_addr,
                              uint8_t readwrite) {
  int x;

  if (readwrite) {
    slave_addr |= I2C_READ;
  } else {
    slave_addr &= ~I2C_READ;
  }

  SCL_LOW(d);

  for (x = 7; x >= 0; x--) {
    SDA_WRITE_VAL(d, slave_addr & (1 << x));
    DELAY_US(d, SW_I2C_WAIT_TIME);
    I2C_CLK_DATA_OUT(d);
  }
}

static void i2c_register_address(const sw_i2c_t *d, uint8_t addr) {
  int x;

  SCL_LOW(d);

  for (x = 7; x >= 0; x--) {
    SDA_WRITE_VAL(d, addr & (1 << x));
    DELAY_US(d, SW_I2C_WAIT_TIME);
    I2C_CLK_DATA_OUT(d);
  }
}

static void i2c_send_ack(sw_i2c_t *d) {
  SET_SDA_OUTPUT(d);
  SDA_LOW(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
  SCL_HIGH(d);
  DELAY_US(d, SW_I2C_WAIT_TIME << 1);
  SDA_LOW(d);
  DELAY_US(d, SW_I2C_WAIT_TIME << 1);
  SCL_LOW(d);
  SET_SDA_OUTPUT(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
}

static void sw_i2c_write_data(sw_i2c_t *d, uint8_t data) {
  int x;
  SCL_LOW(d);
  for (x = 7; x >= 0; x--) {
    SDA_WRITE_VAL(d, data & (1 << x));
    DELAY_US(d, SW_I2C_WAIT_TIME);
    I2C_CLK_DATA_OUT(d);
  }
}

static uint8_t sw_i2c_read_data(sw_i2c_t *d) {
  int x;
  uint8_t readdata = 0;
  SET_SDA_INPUT(d);
  for (x = 8; x--;) {
    SCL_HIGH(d);
    readdata <<= 1;
    if (SDA_READ_VAL(d))
      readdata |= 0x01;
    DELAY_US(d, SW_I2C_WAIT_TIME);
    SCL_LOW(d);
    DELAY_US(d, SW_I2C_WAIT_TIME);
  }
  SET_SDA_OUTPUT(d);
  return readdata;
}

uint8_t sw_i2c_read_8addr(sw_i2c_t *d, uint8_t slave_addr, uint8_t reg_addr,
                          uint8_t *buf, uint8_t len) {
  uint8_t returnack = TRUE;
  uint8_t index;

  if (d == NULL)
    return FALSE;

  if (!len)
    return FALSE;

  I2C_PORT_INIT(d);
  i2c_start_condition(d);
  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  i2c_register_address(d, reg_addr);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  i2c_start_condition(d);
  i2c_slave_address(d, slave_addr, READ_CMD);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  if (len > 1) {
    for (index = 0; index < (len - 1); index++) {
      DELAY_US(d, SW_I2C_WAIT_TIME);
      buf[index] = sw_i2c_read_data(d);
      i2c_send_ack(d);
    }
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  buf[len - 1] = sw_i2c_read_data(d);
  i2c_check_not_ack(d);
  i2c_stop_condition(d);

  return returnack;
}

uint8_t sw_i2c_read_16addr(sw_i2c_t *d, uint8_t slave_addr, uint16_t reg_addr,
                           uint8_t *buf, uint8_t len) {
  uint8_t returnack = TRUE;
  uint8_t index;

  if (d == NULL)
    return FALSE;

  if (!len)
    return FALSE;

  I2C_PORT_INIT(d);
  i2c_start_condition(d);
  // 写ID
  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  // 写高八位地址
  i2c_register_address(d, (uint8_t)(reg_addr >> 8));
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  // 写低八位地址
  i2c_register_address(d, (uint8_t)reg_addr);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  // 重启I2C总线
  i2c_start_condition(d);
  // 读ID
  i2c_slave_address(d, slave_addr, READ_CMD);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  // 循环读数据
  if (len > 1) {
    for (index = 0; index < (len - 1); index++) {
      DELAY_US(d, SW_I2C_WAIT_TIME);
      buf[index] = sw_i2c_read_data(d);
      i2c_send_ack(d);
    }
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  buf[len - 1] = sw_i2c_read_data(d);
  i2c_check_not_ack(d);
  i2c_stop_condition(d);

  return returnack;
}

uint8_t sw_i2c_write_8addr(sw_i2c_t *d, uint8_t slave_addr, uint8_t reg_addr,
                           const uint8_t *buf, uint8_t len) {
  uint8_t returnack = TRUE;
  uint8_t index;

  if (d == NULL)
    return FALSE;

  if (!len)
    return FALSE;

  I2C_PORT_INIT(d);
  i2c_start_condition(d);
  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  i2c_register_address(d, reg_addr);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  for (index = 0; index < len; index++) {
    sw_i2c_write_data(d, buf[index]);
    if (!i2c_check_ack(d)) {
      returnack = FALSE;
    }
    DELAY_US(d, SW_I2C_WAIT_TIME);
  }
  i2c_stop_condition(d);
  return returnack;
}

uint8_t sw_i2c_write_16addr(sw_i2c_t *d, uint8_t slave_addr, uint16_t reg_addr,
                            const uint8_t *buf, uint8_t len) {
  uint8_t returnack = TRUE;
  uint8_t index;

  if (d == NULL)
    return FALSE;

  if (!len)
    return FALSE;

  I2C_PORT_INIT(d);
  i2c_start_condition(d);
  // 写ID
  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  // 写高八位地址
  i2c_register_address(d, (uint8_t)(reg_addr >> 8));
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  // 写低八位地址
  i2c_register_address(d, (uint8_t)reg_addr);
  if (!i2c_check_ack(d)) {
    returnack = FALSE;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);
  // 写数据
  for (index = 0; index < len; index++) {
    sw_i2c_write_data(d, buf[index]);
    if (!i2c_check_ack(d)) {
      returnack = FALSE;
    }
    DELAY_US(d, SW_I2C_WAIT_TIME);
  }
  i2c_stop_condition(d);
  return returnack;
}

uint8_t sw_i2c_check_slave_addr(sw_i2c_t *d, uint8_t slave_addr) {
  uint8_t returnack = TRUE;
  i2c_start_condition(d);
  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    i2c_stop_condition(d);
    returnack = FALSE;
  }
  i2c_stop_condition(d);
  return returnack;
}
