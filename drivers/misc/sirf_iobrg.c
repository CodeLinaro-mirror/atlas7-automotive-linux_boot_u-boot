#include <common.h>
#include <asm/io.h>
#include <asm/arch/cpu.h>

static void sirfsoc_rtc_iobrg_wait_sync(void)
{
	while (readl(CPU_IO_BRIDGE + CPUIOBRG_CTRL))
		;
}

u32 sirfsoc_rtc_iobrg_readl(u32 addr)
{
	writel(addr, CPU_IO_BRIDGE + CPUIOBRG_ADDR);
	writel(0x00, CPU_IO_BRIDGE + CPUIOBRG_WRBE);
	writel(0x01, CPU_IO_BRIDGE + CPUIOBRG_CTRL);
	sirfsoc_rtc_iobrg_wait_sync();

	return readl(CPU_IO_BRIDGE + CPUIOBRG_DATA);
}

void sirfsoc_rtc_iobrg_writel(u32 val, u32 addr)
{
	writel(0xf1, CPU_IO_BRIDGE + CPUIOBRG_WRBE);
	writel(addr, CPU_IO_BRIDGE + CPUIOBRG_ADDR);
	writel(val, CPU_IO_BRIDGE + CPUIOBRG_DATA);
	writel(0x1, CPU_IO_BRIDGE + CPUIOBRG_CTRL);
	sirfsoc_rtc_iobrg_wait_sync();
}
