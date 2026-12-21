/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* Eight evenly distributed scan phases, used only while the intro runs.
 * The application writes the inactive bank before swapping one byte. */
static uint8_t intro_masks[2][8][FM1_NCOL];
static volatile uint8_t intro_bank; /* 0 = ordinary LED scan, otherwise bank + 1 */
