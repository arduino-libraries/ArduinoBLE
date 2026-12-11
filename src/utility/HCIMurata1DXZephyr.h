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

/*
 * Murata 1DX (Infineon CYW4343W) Bluetooth controller on Zephyr, as on
 * Opta, Portenta H7, GIGA R1 and Nicla Vision.
 */

#ifndef _HCI_MURATA_1DX_ZEPHYR_H_
#define _HCI_MURATA_1DX_ZEPHYR_H_

#include <zephyr/devicetree.h>

#if CONFIG_CYW4343W_MURATA_1DX

// The controller node: the "infineon,bt-hci-uart" child of the HCI UART.
#define MURATA_NODE DT_CHILD(DT_CHOSEN(zephyr_bt_hci), murata_1dx)

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Closes the HCI transport and powers the controller off, as the mbed core
 * does. The next bt_enable_raw() opens the transport again, which powers the
 * controller on.
 *
 * Implemented in C: <zephyr/drivers/bluetooth.h> does not build as C++.
 */
void murata_1dx_close(void);

#ifdef __cplusplus
}
#endif

#endif /* CONFIG_CYW4343W_MURATA_1DX */

#endif /* _HCI_MURATA_1DX_ZEPHYR_H_ */
