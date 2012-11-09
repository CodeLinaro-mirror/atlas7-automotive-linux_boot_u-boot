#include <common.h>
#include <asm/io.h>
#include <asm/arch/i2c.h>
#include <asm/arch/rst.h>
#include <asm/arch/clk.h>
#include <asm/arch/gpio.h>

typedef u32 UINT32;
typedef volatile UINT32 VUINT32;
#ifndef bool_WAS_DEFINED
typedef enum { false = 0, true = 1 } bool;
#endif
typedef struct SIRF_I2C_REG
{
	VUINT32 clkCtrl;
	VUINT32 res1[2];

	VUINT32 status;
	VUINT32 ctrl;
	VUINT32 ioCtrl;
	VUINT32 sdaDelay;
	VUINT32 cmdStart;
	VUINT32 res2[4];

	VUINT32 cmd[16];
	VUINT32 res3[4];

	VUINT32 data[4];
}SIRF_I2C_REG;

static const u32 g_i2cPortBaseAdrs[] = {I2C0_MODULE_BASE, I2C1_MODULE_BASE};
static int g_isI2cInit[] = {false, false};

static bool errPrint(char *u_pCalled, char *u_pCalling)
{
	printf("Error! Failed to call %s() in %s(). \r\n", u_pCalled, u_pCalling);

	return false;
}
#define failedCall(x)	   errPrint(x, (char *)(__FUNCTION__))

bool i2cInit(int u_portIndex, u32 u_clockRate)
{
	SIRF_I2C_REG *pI2cReg = (SIRF_I2C_REG *)g_i2cPortBaseAdrs[u_portIndex];
	u32 temp;

	if(0 == u_portIndex)
	{
#ifdef CONFIG_ARCH_MARCO
	writel(0x0c000000, GPIO_PAD_EN_CLR(2));
	writel(RESET_SR_I2C0_RST, RESET_SR0_SET);
	writel(readl(CLKC_CLK_EN1) | CLK_I2C0_EN, CLKC_CLK_EN1);
	writel(RESET_SR_I2C0_RST, RESET_SR0_CLR);
#else
	writel(readl(GPIO_PAD_EN(2)) & ~0x0c000000, GPIO_PAD_EN(2));
	writel(readl(RESET_SR0) | RESET_SR_I2C0_RST, RESET_SR0);
	writel(readl(CLKC_CLK_EN1) | CLK_I2C0_EN, CLKC_CLK_EN1);
	writel(readl(RESET_SR0) | ~RESET_SR_I2C0_RST, RESET_SR0);
#endif
	}
	else
	{
#ifdef CONFIG_ARCH_MARCO
	writel(0x0000a000, GPIO_PAD_EN_CLR(0));
	writel(RESET_SR_I2C1_RST, RESET_SR0_SET);
	writel(readl(CLKC_CLK_EN1) | CLK_I2C1_EN, CLKC_CLK_EN1);
	writel(RESET_SR_I2C1_RST, RESET_SR0_CLR);
#else
	writel(readl(GPIO_PAD_EN(0)) & ~0x0000a000, GPIO_PAD_EN(0));
	writel(readl(RESET_SR0) | RESET_SR_I2C1_RST, RESET_SR0);
	writel(readl(CLKC_CLK_EN1) | CLK_I2C1_EN, CLKC_CLK_EN1);
	writel(readl(RESET_SR0) | ~RESET_SR_I2C1_RST, RESET_SR0);
#endif
	}

	if(u_clockRate > 100*1000)
	{
		pI2cReg->clkCtrl = (CONFIG_SYS_CLK_FREQ / u_clockRate) * 2 / 11;   /*ratio 5.5*/
	}
	else
	{
		pI2cReg->clkCtrl = CONFIG_SYS_CLK_FREQ / u_clockRate / 5;		  /*ratio 5*/
	}

	if(pI2cReg->clkCtrl > 0x1e)
	{
		temp = I2C_10_IOCLK_FILTER;
	}
	else if(pI2cReg->clkCtrl > 0x12)
	{
		temp = I2C_6_IOCLK_FILTER;
	}
	else if(pI2cReg->clkCtrl > 0x09)
	{
		temp = I2C_3_IOCLK_FILTER;
	}
	else
	{
		temp = I2C_NO_FILTER;
	}

	pI2cReg->clkCtrl = temp | (pI2cReg->clkCtrl > 0xff ? 0xff : pI2cReg->clkCtrl);
	pI2cReg->ctrl	= I2C_CTRL_CORE_EN | I2C_CTRL_MODE_M;

	return true;
}

static bool i2cWaitStatus(SIRF_I2C_REG *pI2cReg, u32 u_status)
{
	u32 startTick = get_timer(0);

	while (get_timer(startTick) < 50)
	{
		if(u_status >= 0x10)   /*INT status*/
		{
			if( (pI2cReg->status & u_status) != 0)
			{
				pI2cReg->status |= u_status;
				return true;
			}
		}
		else				  /* bus status*/
		{
			if( (pI2cReg->status & u_status) == 0) return true;
		}
	}

	return false;
}

bool i2cRead(int u_portIndex, u32 u_devAdrs, u32 u_regAdrs, u8 *v_pData)
{
	SIRF_I2C_REG *pI2cReg = (SIRF_I2C_REG *)g_i2cPortBaseAdrs[u_portIndex];

	if(false == i2cWaitStatus(pI2cReg, I2C_STATUS_BUSY))
	{
		return failedCall("i2cWaitStatus(I2C_STATUS_BUSY)");
	}

	pI2cReg->cmd[0] = I2C_CMD_SEND_START | I2C_CMD_WRITE;
	pI2cReg->cmd[1] = u_devAdrs;
	pI2cReg->cmd[2] = I2C_CMD_WRITE | I2C_CMD_SEND_STOP;
	pI2cReg->cmd[3] = u_regAdrs;
	pI2cReg->cmd[4] = I2C_CMD_SEND_START | I2C_CMD_WRITE;
	pI2cReg->cmd[5] = u_devAdrs | 0x01;
	pI2cReg->cmd[6] = I2C_CMD_READ | I2C_CMD_NACK | I2C_CMD_SEND_STOP;
	pI2cReg->cmdStart = 1;			/*start command*/

	if(false == i2cWaitStatus(pI2cReg, I2C_STATUS_CMD_FINISH_INT))
	{
		return failedCall("i2cWaitStatus(I2C_STATUS_CMD_FINISH_INT)");
	}
	if((pI2cReg->status & I2C_STATUS_ERROR_INT) != 0)
	{
		printf("Error! I2C error in i2cWrite().  \r\n");
		return false;
	}

	pI2cReg->status |= I2C_STATUS_CMD_FINISH_INT | I2C_STATUS_ERROR_INT;

	*v_pData = (u8 )pI2cReg->data[0];

	return true;
}


bool i2cWrite(int u_portIndex, u32 u_devAdrs, u32 u_regAdrs, u8 u_data)
{
	SIRF_I2C_REG *pI2cReg = (SIRF_I2C_REG *)g_i2cPortBaseAdrs[u_portIndex];

	if(false == i2cWaitStatus(pI2cReg, I2C_STATUS_BUSY))
	{
		return false; /* failedCall("i2cWaitStatus(I2C_STATUS_BUSY)"); */
	}

	pI2cReg->cmd[0] = I2C_CMD_SEND_START | I2C_CMD_WRITE;
	pI2cReg->cmd[1] = u_devAdrs;
	pI2cReg->cmd[2] = I2C_CMD_WRITE | I2C_CMD_NACK;
	pI2cReg->cmd[3] = u_regAdrs;
	pI2cReg->cmd[4] = I2C_CMD_WRITE | I2C_CMD_NACK | I2C_CMD_SEND_STOP;
	pI2cReg->cmd[5] = u_data;
	pI2cReg->cmdStart = 1;			/*start command*/

	if(false == i2cWaitStatus(pI2cReg, I2C_STATUS_CMD_FINISH_INT))
	{
		return failedCall("i2cWaitStatus(I2C_STATUS_CMD_FINISH_INT)");
	}
	if((pI2cReg->status & I2C_STATUS_ERROR_INT) != 0)
	{
		printf("Error! I2C error in i2cWrite().  \r\n");
		return false;
	}

	pI2cReg->status |= I2C_STATUS_CMD_FINISH_INT | I2C_STATUS_ERROR_INT;

	return true;
}

bool DevRegBitModify(int u_portIndex, u32 u_devAdrs, u32 u_regAdrs, u8 u_bitMap, bool u_isSet)
{
	u8 value;

	if(false == g_isI2cInit[u_portIndex])
	{
		if(false == i2cInit(u_portIndex, 20*1000))
		{
			return failedCall("i2cInit");
		}

		g_isI2cInit[u_portIndex] = true;
	}

	if(false == i2cRead(u_portIndex, u_devAdrs, u_regAdrs, &value))
	{
		return failedCall("i2cRead");
	}

	if(true == u_isSet)
	{
		value |= u_bitMap;
	}
	else
	{
		value &= ~u_bitMap;
	}

	if(false == i2cWrite(u_portIndex, u_devAdrs, u_regAdrs, value))
	{
		return false; /* failedCall("i2cWrite"); */
	}

	return true;
}

bool i2cDevRegBitSet(int u_portIndex, u32 u_devAdrs, u32 u_regAdrs, u8 u_bitMap)
{
	return DevRegBitModify(u_portIndex, u_devAdrs, u_regAdrs, u_bitMap, true);
}

bool i2cDevRegBitClear(int u_portIndex, u32 u_devAdrs, u32 u_regAdrs, u8 u_bitMap)
{
	return DevRegBitModify(u_portIndex, u_devAdrs, u_regAdrs, u_bitMap, false);
}
