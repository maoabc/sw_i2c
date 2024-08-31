
#include "sw_i2c.h"

#define I2C_READ 0x01
#define READ_CMD 1
#define WRITE_CMD 0

#define READ_SDA(_d) (_d)->hal_io_ctl(HAL_IO_GET_SDA_LEVEL)

#define WRITE_SDA(_d, _out)                                                    \
  (_d)->hal_io_ctl((_out) ? HAL_IO_SET_SDA_HIGH : HAL_IO_SET_SDA_LOW)

#define SCL_HIGH(_d) (_d)->hal_io_ctl(HAL_IO_SET_SCL_HIGH)

#define SCL_LOW(_d) (_d)->hal_io_ctl(HAL_IO_SET_SCL_LOW)

#define SDA_HIGH(_d) (_d)->hal_io_ctl(HAL_IO_SET_SDA_HIGH)

#define SDA_LOW(_d) (_d)->hal_io_ctl(HAL_IO_SET_SDA_LOW)

#define SDA_IN(_d) (_d)->hal_io_ctl(HAL_IO_SET_SDA_INPUT)

#define SDA_OUT(_d) (_d)->hal_io_ctl(HAL_IO_SET_SDA_OUTPUT)

#define DELAY_US(_d, _us) (_d)->hal_delay_us(_us)

void sw_i2c_init(const sw_i2c_t *d) { d->hal_init(); }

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
  SDA_IN(d);
  SCL_HIGH(d);
  ack = 0;
  DELAY_US(d, SW_I2C_WAIT_TIME);
  for (i = 10; i > 0; i--) {
    temp = !(READ_SDA(d));
    if (temp) {
      ack = 1;
      break;
    }
  }
  SCL_LOW(d);
  SDA_OUT(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
  return ack;
}

static void i2c_check_not_ack(const sw_i2c_t *d) {
  SDA_IN(d);
  I2C_CLK_DATA_OUT(d);
  SDA_OUT(d);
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
    WRITE_SDA(d, slave_addr & (1 << x));
    DELAY_US(d, SW_I2C_WAIT_TIME);
    I2C_CLK_DATA_OUT(d);
  }
}

static void i2c_register_address(const sw_i2c_t *d, uint8_t addr) {
  int x;

  SCL_LOW(d);

  for (x = 7; x >= 0; x--) {
    WRITE_SDA(d, addr & (1 << x));
    DELAY_US(d, SW_I2C_WAIT_TIME);
    I2C_CLK_DATA_OUT(d);
  }
}

static void i2c_send_ack(const sw_i2c_t *d) {
  SDA_OUT(d);
  SDA_LOW(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
  SCL_HIGH(d);
  DELAY_US(d, SW_I2C_WAIT_TIME << 1);
  SDA_LOW(d);
  DELAY_US(d, SW_I2C_WAIT_TIME << 1);
  SCL_LOW(d);
  DELAY_US(d, SW_I2C_WAIT_TIME);
}

static void sw_i2c_write_data(const sw_i2c_t *d, uint8_t data) {
  int x;
  SCL_LOW(d);
  for (x = 7; x >= 0; x--) {
    WRITE_SDA(d, data & (1 << x));
    DELAY_US(d, SW_I2C_WAIT_TIME);
    I2C_CLK_DATA_OUT(d);
  }
}

static uint8_t sw_i2c_read_data(const sw_i2c_t *d) {
  int x;
  uint8_t readdata = 0;
  SDA_IN(d);
  for (x = 8; x--;) {
    SCL_HIGH(d);
    readdata <<= 1;
    if (READ_SDA(d))
      readdata |= 0x01;
    DELAY_US(d, SW_I2C_WAIT_TIME);
    SCL_LOW(d);
    DELAY_US(d, SW_I2C_WAIT_TIME);
  }
  SDA_OUT(d);
  return readdata;
}

uint8_t sw_i2c_read_8addr(const sw_i2c_t *d, uint8_t slave_addr,
                          uint8_t reg_addr, uint8_t *buf, uint8_t len) {
  uint8_t returnack = 0;
  uint8_t index;

  if (d == NULL)
    return 1;

  if (!len)
    return 1;

  I2C_PORT_INIT(d);
  i2c_start_condition(d);
  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  i2c_register_address(d, reg_addr);
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  i2c_start_condition(d);
  i2c_slave_address(d, slave_addr, READ_CMD);
  if (!i2c_check_ack(d)) {
    returnack = 2;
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

uint8_t sw_i2c_read_16addr(const sw_i2c_t *d, uint8_t slave_addr,
                           uint16_t reg_addr, uint8_t *buf, uint8_t len) {
  uint8_t returnack = 0;
  uint8_t index;

  if (d == NULL)
    return 1;

  if (!len)
    return 1;

  I2C_PORT_INIT(d);
  i2c_start_condition(d);

  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  i2c_register_address(d, (uint8_t)(reg_addr >> 8));
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  i2c_register_address(d, (uint8_t)reg_addr);
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }

  DELAY_US(d, SW_I2C_WAIT_TIME);

  i2c_start_condition(d);

  i2c_slave_address(d, slave_addr, READ_CMD);
  if (!i2c_check_ack(d)) {
    returnack = 2;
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

uint8_t sw_i2c_write_8addr(const sw_i2c_t *d, uint8_t slave_addr,
                           uint8_t reg_addr, const uint8_t *buf, uint8_t len) {
  uint8_t returnack = 0;
  uint8_t index;

  if (d == NULL)
    return 1;

  if (!len)
    return 1;

  I2C_PORT_INIT(d);
  i2c_start_condition(d);
  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  i2c_register_address(d, reg_addr);
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  for (index = 0; index < len; index++) {
    sw_i2c_write_data(d, buf[index]);
    if (!i2c_check_ack(d)) {
      returnack = 2;
    }
    DELAY_US(d, SW_I2C_WAIT_TIME);
  }
  i2c_stop_condition(d);
  return returnack;
}

uint8_t sw_i2c_write_16addr(const sw_i2c_t *d, uint8_t slave_addr,
                            uint16_t reg_addr, uint8_t *buf, uint8_t len) {
  uint8_t returnack = 0;
  uint8_t index;

  if (d == NULL)
    return 1;

  if (!len)
    return 1;

  I2C_PORT_INIT(d);
  i2c_start_condition(d);

  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  i2c_register_address(d, (uint8_t)(reg_addr >> 8));
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  i2c_register_address(d, (uint8_t)reg_addr);
  if (!i2c_check_ack(d)) {
    returnack = 2;
  }
  DELAY_US(d, SW_I2C_WAIT_TIME);

  for (index = 0; index < len; index++) {
    sw_i2c_write_data(d, buf[index]);
    if (!i2c_check_ack(d)) {
      returnack = 2;
    }
    DELAY_US(d, SW_I2C_WAIT_TIME);
  }
  i2c_stop_condition(d);
  return returnack;
}

uint8_t sw_i2c_check_slave_addr(const sw_i2c_t *d, uint8_t slave_addr) {
  uint8_t returnack =0;
  i2c_start_condition(d);
  i2c_slave_address(d, slave_addr, WRITE_CMD);
  if (!i2c_check_ack(d)) {
    i2c_stop_condition(d);
    returnack = 2;
  }
  i2c_stop_condition(d);
  return returnack;
}
