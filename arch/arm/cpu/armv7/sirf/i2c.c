#include <common.h>
#include <asm/io.h>
#include <asm/arch/i2c.h>
#include <asm/arch/rst.h>
#include <asm/arch/clk.h>
#include <asm/arch/clkc.h>
#include <asm/arch/gpio.h>
#include <asm/arch/ioctop.h>

struct sirf_i2c_reg {
	u32 clk_ctrl;
	u32 res1[2];

	u32 status;
	u32 ctrl;
	u32 io_ctrl;
	u32 sda_delay;
	u32 cmd_start;
	u32 res2[4];

	u32 cmd[16];
	u32 res3[4];

	u32 data[4];
};

static const u32 i2c_port_base_addr[] = {I2C0_MODULE_BASE, I2C1_MODULE_BASE};
static bool is_i2c_init[] = {false, false};

static bool err_print(char *called, char *calling)
{
	printf("Error! Failed to call %s() in %s(). \r\n", called, calling);

	return false;
}
#define failed_call(x)	   err_print(x, (char *)(__func__))

bool i2c_init(int port_index, u32 clock_rate)
{
	struct sirf_i2c_reg *i2c_reg =
		(struct sirf_i2c_reg *)i2c_port_base_addr[port_index];
	u32 temp;

	/* TODO: implement i2c init function later. */
	return false;
}

static bool i2c_wait_status(struct sirf_i2c_reg *i2c_reg, u32 u_status)
{
	u32 start_tick = get_timer(0);

	/* Wait at most 10ms for response */
	while (get_timer(start_tick) < 10) {
		if (u_status >= 0x10) {
			if ((i2c_reg->status & u_status) != 0) {
				i2c_reg->status |= u_status;
				return true;
			}
		} else {
			if ((i2c_reg->status & u_status) == 0)
				return true;
		}
	}

	return false;
}

bool i2c_read(int port_index, u32 dev_addr, u32 reg_addr, u8 *data)
{
	struct sirf_i2c_reg *i2c_reg =
		(struct sirf_i2c_reg *)i2c_port_base_addr[port_index];

	if (false == i2c_wait_status(i2c_reg, I2C_STATUS_BUSY))
		return failed_call("i2c_wait_status(I2C_STATUS_BUSY)");

	i2c_reg->cmd[0] = I2C_CMD_SEND_START | I2C_CMD_WRITE;
	i2c_reg->cmd[1] = dev_addr;
	i2c_reg->cmd[2] = I2C_CMD_WRITE | I2C_CMD_SEND_STOP;
	i2c_reg->cmd[3] = reg_addr;
	i2c_reg->cmd[4] = I2C_CMD_SEND_START | I2C_CMD_WRITE;
	i2c_reg->cmd[5] = dev_addr | 0x01;
	i2c_reg->cmd[6] = I2C_CMD_READ | I2C_CMD_NACK | I2C_CMD_SEND_STOP;
	i2c_reg->cmd_start = 1;			/*start command*/

	if (false == i2c_wait_status(i2c_reg, I2C_STATUS_CMD_FINISH_INT))
		return failed_call("i2c_wait_status(CMD_FINISH_INT)");
	if ((i2c_reg->status & I2C_STATUS_ERROR_INT) != 0) {
		printf("Error! I2C error in i2c_write().  \r\n");
		return false;
	}

	i2c_reg->status |= I2C_STATUS_CMD_FINISH_INT | I2C_STATUS_ERROR_INT;

	*data = (u8)i2c_reg->data[0];

	return true;
}


bool i2c_write(int port_index, u32 dev_addr, u32 reg_addr, u8 u_data)
{
	struct sirf_i2c_reg *i2c_reg =
		(struct sirf_i2c_reg *)i2c_port_base_addr[port_index];

	if (false == i2c_wait_status(i2c_reg, I2C_STATUS_BUSY))
		return false;

	i2c_reg->cmd[0] = I2C_CMD_SEND_START | I2C_CMD_WRITE;
	i2c_reg->cmd[1] = dev_addr;
	i2c_reg->cmd[2] = I2C_CMD_WRITE | I2C_CMD_NACK;
	i2c_reg->cmd[3] = reg_addr;
	i2c_reg->cmd[4] = I2C_CMD_WRITE | I2C_CMD_NACK | I2C_CMD_SEND_STOP;
	i2c_reg->cmd[5] = u_data;
	i2c_reg->cmd_start = 1;			/*start command*/

	if (false == i2c_wait_status(i2c_reg, I2C_STATUS_CMD_FINISH_INT))
		return failed_call("i2c_wait_status(CMD_FINISH_INT)");
	if ((i2c_reg->status & I2C_STATUS_ERROR_INT) != 0) {
		printf("Error! I2C error in i2c_write().  \r\n");
		return false;
	}

	i2c_reg->status |= I2C_STATUS_CMD_FINISH_INT | I2C_STATUS_ERROR_INT;

	return true;
}

bool dev_reg_bit_modify(int port_index, u32 dev_addr, u32 reg_addr,
	u8 bit_map, bool is_set)
{
	u8 value;

	if (is_i2c_init[port_index] == false)
		if (i2c_init(port_index, 20*1000) == false)
			return failed_call("i2c_init");

	if (false == i2c_read(port_index, dev_addr, reg_addr, &value))
		return failed_call("i2c_read");

	if (true == is_set)
		value |= bit_map;
	else
		value &= ~bit_map;

	if (false == i2c_write(port_index, dev_addr, reg_addr, value))
		return false; /* failed_call("i2c_write"); */

	return true;
}

bool i2c_dev_reg_read(int port_index, u32 dev_addr, u32 reg_addr,
	u8 *value)
{
	if (!is_i2c_init[port_index])
		if (!i2c_init(port_index, 20*1000))
			return failed_call("i2c_init");

	if (!i2c_read(port_index, dev_addr, reg_addr, value))
		return failed_call("i2c_read");
	else
		return 1;
}

bool i2c_dev_reg_bit_set(int port_index, u32 dev_addr, u32 reg_addr,
	u8 bit_map)
{
	return dev_reg_bit_modify(port_index, dev_addr, reg_addr,
		bit_map, true);
}

bool i2c_dev_reg_bit_clear(int port_index, u32 dev_addr, u32 reg_addr,
	u8 bit_map)
{
	return dev_reg_bit_modify(port_index, dev_addr, reg_addr,
		bit_map, false);
}
