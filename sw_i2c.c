
#include "sw_i2c.h"

void sw_i2c_init(sw_i2c_t *d) {
    if (d) {
        d->hal_init();
    }
}

static void sda_out(sw_i2c_t *d, uint8_t out) {
    d->hal_io_ctl(out ? HAL_IO_OPT_SET_SDA_HIGH : HAL_IO_OPT_SET_SDA_LOW, NULL);
}

static void i2c_clk_data_out(sw_i2c_t *d) {
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_HIGH, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW, NULL);
}

static void i2c_port_init(sw_i2c_t *d) {
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_HIGH, NULL);
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_HIGH, NULL);
}


#define sw_i2c_read_sda(_d)\
    (_d)->hal_io_ctl(HAL_IO_OPT_GET_SDA_LEVEL, NULL)


static void i2c_start_condition(sw_i2c_t *d) {
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_HIGH, NULL);
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_HIGH, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_LOW, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME << 1);
}

static void i2c_stop_condition(sw_i2c_t *d) {
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_LOW, NULL);
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_HIGH, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_HIGH, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
}

static uint8_t i2c_check_ack(sw_i2c_t *d) {
    uint8_t ack;
    int i;
    unsigned int temp;
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_INPUT, NULL);
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_HIGH, NULL);
    ack = 0;
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    for (i = 10; i > 0; i--) {
        temp = !(sw_i2c_read_sda(d));
        if (temp) {
            ack = 1;
            break;
        }
    }
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW, NULL);
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_OUTPUT, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    return ack;
}

static void i2c_check_not_ack(sw_i2c_t *d) {
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_INPUT, NULL);
    i2c_clk_data_out(d);
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_OUTPUT, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
}

static void i2c_slave_address(sw_i2c_t *d, uint8_t slave_addr, uint8_t readwrite) {
    int x;

    if (readwrite) {
        slave_addr |= I2C_READ;
    } else {
        slave_addr &= ~I2C_READ;
    }

    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW, NULL);

    for (x = 7; x >= 0; x--) {
        sda_out(d, slave_addr & (1 << x));
        d->hal_delay_us(SW_I2C_WAIT_TIME);
        i2c_clk_data_out(d);

    }
}

static void i2c_register_address(sw_i2c_t *d, uint8_t addr) {
    int x;

    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW, NULL);

    for (x = 7; x >= 0; x--) {
        sda_out(d, addr & (1 << x));
        d->hal_delay_us(SW_I2C_WAIT_TIME);
        i2c_clk_data_out(d);
    }
}

static void i2c_send_ack(sw_i2c_t *d) {
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_OUTPUT, NULL);
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_LOW, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_HIGH, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME << 1);
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_LOW, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME << 1);
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW, NULL);
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_OUTPUT, NULL);
    d->hal_delay_us(SW_I2C_WAIT_TIME);
}

static void sw_i2c_write_data(sw_i2c_t *d, uint8_t data) {
    int x;
    d->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW, NULL);
    for (x = 7; x >= 0; x--) {
        sda_out(d, data & (1 << x));
        d->hal_delay_us(SW_I2C_WAIT_TIME);
        i2c_clk_data_out(d);
    }
}

static uint8_t sw_i2c_read_data(sw_i2c_t *d) {
    int x;
    uint8_t readdata = 0;
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_INPUT, NULL);
    for (x = 8; x--;) {
        d->hal_io_ctl(HAL_IO_OPT_SET_SCL_HIGH, NULL);
        readdata <<= 1;
        if (sw_i2c_read_sda(d))
            readdata |= 0x01;
        d->hal_delay_us(SW_I2C_WAIT_TIME);
        d->hal_io_ctl(HAL_IO_OPT_SET_SCL_LOW, NULL);
        d->hal_delay_us(SW_I2C_WAIT_TIME);
    }
    d->hal_io_ctl(HAL_IO_OPT_SET_SDA_OUTPUT, NULL);
    return readdata;
}

uint8_t
sw_i2c_read_8addr(sw_i2c_t *d, uint8_t slave_addr, uint8_t reg_addr, uint8_t *buf, uint8_t len) {
    uint8_t returnack = TRUE;
    uint8_t index;

    if (d == NULL) return FALSE;

    if (!len) return FALSE;

    i2c_port_init(d);
    i2c_start_condition(d);
    i2c_slave_address(d, slave_addr, WRITE_CMD);
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    i2c_register_address(d, reg_addr);
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    i2c_start_condition(d);
    i2c_slave_address(d, slave_addr, READ_CMD);
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    if (len > 1) {
        for (index = 0; index < (len - 1); index++) {
            d->hal_delay_us(SW_I2C_WAIT_TIME);
            buf[index] = sw_i2c_read_data(d);
            i2c_send_ack(d);
        }
    }
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    buf[len - 1] = sw_i2c_read_data(d);
    i2c_check_not_ack(d);
    i2c_stop_condition(d);

    return returnack;
}

uint8_t
sw_i2c_read_16addr(sw_i2c_t *d, uint8_t slave_addr, uint16_t reg_addr, uint8_t *buf, uint8_t len) {
    uint8_t returnack = TRUE;
    uint8_t index;

    if (d == NULL) return FALSE;

    if (!len) return FALSE;

    i2c_port_init(d);
    i2c_start_condition(d);

    i2c_slave_address(d, slave_addr, WRITE_CMD);
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    i2c_register_address(d, (uint8_t) (reg_addr >> 8));
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    i2c_register_address(d, (uint8_t) reg_addr);
    if (!i2c_check_ack(d)) { returnack = FALSE; }

    d->hal_delay_us(SW_I2C_WAIT_TIME);

    i2c_start_condition(d);

    i2c_slave_address(d, slave_addr, READ_CMD);
    if (!i2c_check_ack(d)) { returnack = FALSE; }

    if (len > 1) {
        for (index = 0; index < (len - 1); index++) {
            d->hal_delay_us(SW_I2C_WAIT_TIME);
            buf[index] = sw_i2c_read_data(d);
            i2c_send_ack(d);
        }
    }
    d->hal_delay_us(SW_I2C_WAIT_TIME);
    buf[len - 1] = sw_i2c_read_data(d);
    i2c_check_not_ack(d);
    i2c_stop_condition(d);

    return returnack;
}

uint8_t
sw_i2c_write_8addr(sw_i2c_t *d, uint8_t slave_addr, uint8_t reg_addr,const uint8_t *buf, uint8_t len) {
    uint8_t returnack = TRUE;
    uint8_t index;

    if (d == NULL) return FALSE;

    if (!len) return FALSE;

    i2c_port_init(d);
    i2c_start_condition(d);
    i2c_slave_address(d, slave_addr, WRITE_CMD);
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    i2c_register_address(d, reg_addr);
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    for (index = 0; index < len; index++) {
        sw_i2c_write_data(d, buf[index]);
        if (!i2c_check_ack(d)) { returnack = FALSE; }
        d->hal_delay_us(SW_I2C_WAIT_TIME);
    }
    i2c_stop_condition(d);
    return returnack;
}

uint8_t
sw_i2c_write_16addr(sw_i2c_t *d, uint8_t slave_addr, uint16_t reg_addr, uint8_t *buf, uint8_t len) {
    uint8_t returnack = TRUE;
    uint8_t index;

    if (d == NULL) return FALSE;

    if (!len) return FALSE;

    i2c_port_init(d);
    i2c_start_condition(d);

    i2c_slave_address(d, slave_addr, WRITE_CMD);
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    i2c_register_address(d, (uint8_t) (reg_addr >> 8));
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    i2c_register_address(d, (uint8_t) reg_addr);
    if (!i2c_check_ack(d)) { returnack = FALSE; }
    d->hal_delay_us(SW_I2C_WAIT_TIME);

    for (index = 0; index < len; index++) {
        sw_i2c_write_data(d, buf[index]);
        if (!i2c_check_ack(d)) { returnack = FALSE; }
        d->hal_delay_us(SW_I2C_WAIT_TIME);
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
