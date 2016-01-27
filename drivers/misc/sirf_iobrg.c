#include <common.h>
#include <asm/io.h>
#include <asm/arch/cpu.h>

#define A7DA_PWRC_TESTANDSET_0	0x188D0078
#define request_hwlock()	while (!readl(A7DA_PWRC_TESTANDSET_0))
#define release_hwlock()	writel(1, A7DA_PWRC_TESTANDSET_0)

static void sirfsoc_rtc_iobrg_wait_sync(void)
{
	while (readl(CPU_IO_BRIDGE + CPUIOBRG_CTRL))
		;
}

u32 sirfsoc_rtc_iobrg_readl(u32 addr)
{
	u32 val;

	request_hwlock();
	writel(addr, CPU_IO_BRIDGE + CPUIOBRG_ADDR);
	writel(0x00, CPU_IO_BRIDGE + CPUIOBRG_WRBE);
	writel(0x01, CPU_IO_BRIDGE + CPUIOBRG_CTRL);
	sirfsoc_rtc_iobrg_wait_sync();
	val = readl(CPU_IO_BRIDGE + CPUIOBRG_DATA);
	release_hwlock();
	return val;
}

void sirfsoc_rtc_iobrg_writel(u32 val, u32 addr)
{
	request_hwlock();
	writel(0xf1, CPU_IO_BRIDGE + CPUIOBRG_WRBE);
	writel(addr, CPU_IO_BRIDGE + CPUIOBRG_ADDR);
	writel(val, CPU_IO_BRIDGE + CPUIOBRG_DATA);
	writel(0x1, CPU_IO_BRIDGE + CPUIOBRG_CTRL);
	sirfsoc_rtc_iobrg_wait_sync();
	release_hwlock();
}
