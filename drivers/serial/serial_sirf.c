/*
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <common.h>
#include <asm/io.h>
#include <asm/arch/uart.h>
#include <serial.h>

DECLARE_GLOBAL_DATA_PTR;

#define CONFIG_CONS_INDEX	1

int uart_config(int baudrate)
{
	return 0;
}

static void uart_putc(const char c)
{
	while (readl(UART1_TXFIFO_STATUS) & UART1_TXFIFO_FULL)
		;
	writel((unsigned long)c, UART1_TXFIFO_DATA);
}

static char uart_getc(void)
{
	while (readl(UART1_RXFIFO_STATUS) & UART1_RXFIFO_EMPTY)
		;
	return ((char)readl(UART1_RXFIFO_DATA));
}

void _serial_putc(const char c, const int port)
{
	if (c == '\n')
		uart_putc('\r');
	uart_putc(c);
}

void _serial_putc_raw(const char c, const int port)
{
	uart_putc(c);
}

void _serial_puts (const char *s,const int port)
{
    while (*s)
		_serial_putc (*s++, port);
}

int _serial_getc(const int port)
{
	return uart_getc();
}

int _serial_tstc(const int port)
{
	return !(readl(UART1_RXFIFO_STATUS) & UART1_RXFIFO_EMPTY);
}

void _serial_setbrg (const int port)
{
	uart_config(gd->baudrate);
}

void sirfsoc_serial_putc(const char c)
{
	_serial_putc(c, CONFIG_CONS_INDEX);
}

void serial_putc_raw(const char c)
{
	_serial_putc_raw(c, CONFIG_CONS_INDEX);
}

int sirfsoc_serial_getc(void)
{
	return _serial_getc(CONFIG_CONS_INDEX);
}

int sirfsoc_serial_tstc(void)
{
	return _serial_tstc(CONFIG_CONS_INDEX);
}

void sirfsoc_serial_setbrg(void)
{

}

int sirfsoc_serial_init (void)
{
	return 0;
}

static struct serial_device sirfsoc_serial_drv = {
	.name	= "sirfsoc_serial",
	.start	= sirfsoc_serial_init,
	.stop	= NULL,
	.setbrg	= sirfsoc_serial_setbrg,
	.putc	= sirfsoc_serial_putc,
	.puts	= default_serial_puts,
	.getc	= sirfsoc_serial_getc,
	.tstc	= sirfsoc_serial_tstc,
};

void sirfsoc_serial_initialize(void)
{
	serial_register(&sirfsoc_serial_drv);
}

__weak struct serial_device *default_serial_console(void)
{
	return &sirfsoc_serial_drv;
}
