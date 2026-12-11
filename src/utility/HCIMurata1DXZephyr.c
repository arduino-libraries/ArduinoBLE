/*
  This file is part of the ArduinoBLE library.
  Copyright (c) 2018-2025 Arduino SA. All rights reserved.

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
*/

#if defined(__ZEPHYR__) && !defined(ARDUINO_UNO_Q) && !defined(ARDUINO_NANO_RP2040_CONNECT)

#include "HCIMurata1DXZephyr.h"

#if CONFIG_CYW4343W_MURATA_1DX

#include <zephyr/device.h>
#include <zephyr/drivers/bluetooth.h>
#include <zephyr/drivers/gpio.h>

void murata_1dx_close(void)
{
	(void)bt_hci_close(DEVICE_DT_GET(DT_CHOSEN(zephyr_bt_hci)));

#if DT_NODE_HAS_PROP(MURATA_NODE, bt_reg_on_gpios)
	const struct gpio_dt_spec bt_reg_on = GPIO_DT_SPEC_GET(MURATA_NODE, bt_reg_on_gpios);

	(void)gpio_pin_set_dt(&bt_reg_on, 0);
#endif
}

#endif /* CONFIG_CYW4343W_MURATA_1DX */

#endif
