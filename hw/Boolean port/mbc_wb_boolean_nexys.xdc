# Boolean board constraints for mbc_wb_boolean_nexys.sv (Nexys4 DDR port names).
# Pins are from mbv_wb_boolean.xdc and boolean_pmod_doc.md. Only the port names are changed.

# clk input is from the 100 MHz oscillator on Boolean board
set_property -dict {PACKAGE_PIN F14 IOSTANDARD LVCMOS33} [get_ports CLK100MHZ]
create_clock -period 10.000 -name sys_clk_pin -waveform {0.000 5.000} -add [get_ports CLK100MHZ]

# Set Bank 0 voltage
set_property CFGBVS VCCO [current_design]
set_property CONFIG_VOLTAGE 3.3 [current_design]

# On-board Slide Switches
set_property -dict {PACKAGE_PIN V2 IOSTANDARD LVCMOS33} [get_ports {SW[0]}]
set_property -dict {PACKAGE_PIN U2 IOSTANDARD LVCMOS33} [get_ports {SW[1]}]
set_property -dict {PACKAGE_PIN U1 IOSTANDARD LVCMOS33} [get_ports {SW[2]}]
set_property -dict {PACKAGE_PIN T2 IOSTANDARD LVCMOS33} [get_ports {SW[3]}]
set_property -dict {PACKAGE_PIN T1 IOSTANDARD LVCMOS33} [get_ports {SW[4]}]
set_property -dict {PACKAGE_PIN R2 IOSTANDARD LVCMOS33} [get_ports {SW[5]}]
set_property -dict {PACKAGE_PIN R1 IOSTANDARD LVCMOS33} [get_ports {SW[6]}]
set_property -dict {PACKAGE_PIN P2 IOSTANDARD LVCMOS33} [get_ports {SW[7]}]
set_property -dict {PACKAGE_PIN P1 IOSTANDARD LVCMOS33} [get_ports {SW[8]}]
set_property -dict {PACKAGE_PIN N2 IOSTANDARD LVCMOS33} [get_ports {SW[9]}]
set_property -dict {PACKAGE_PIN N1 IOSTANDARD LVCMOS33} [get_ports {SW[10]}]
set_property -dict {PACKAGE_PIN M2 IOSTANDARD LVCMOS33} [get_ports {SW[11]}]
set_property -dict {PACKAGE_PIN M1 IOSTANDARD LVCMOS33} [get_ports {SW[12]}]
set_property -dict {PACKAGE_PIN L1 IOSTANDARD LVCMOS33} [get_ports {SW[13]}]
set_property -dict {PACKAGE_PIN K2 IOSTANDARD LVCMOS33} [get_ports {SW[14]}]
set_property -dict {PACKAGE_PIN K1 IOSTANDARD LVCMOS33} [get_ports {SW[15]}]

# On-board LEDs
set_property -dict {PACKAGE_PIN G1 IOSTANDARD LVCMOS33} [get_ports {LED[0]}]
set_property -dict {PACKAGE_PIN G2 IOSTANDARD LVCMOS33} [get_ports {LED[1]}]
set_property -dict {PACKAGE_PIN F1 IOSTANDARD LVCMOS33} [get_ports {LED[2]}]
set_property -dict {PACKAGE_PIN F2 IOSTANDARD LVCMOS33} [get_ports {LED[3]}]
set_property -dict {PACKAGE_PIN E1 IOSTANDARD LVCMOS33} [get_ports {LED[4]}]
set_property -dict {PACKAGE_PIN E2 IOSTANDARD LVCMOS33} [get_ports {LED[5]}]
set_property -dict {PACKAGE_PIN E3 IOSTANDARD LVCMOS33} [get_ports {LED[6]}]
set_property -dict {PACKAGE_PIN E5 IOSTANDARD LVCMOS33} [get_ports {LED[7]}]
set_property -dict {PACKAGE_PIN E6 IOSTANDARD LVCMOS33} [get_ports {LED[8]}]
set_property -dict {PACKAGE_PIN C3 IOSTANDARD LVCMOS33} [get_ports {LED[9]}]
set_property -dict {PACKAGE_PIN B2 IOSTANDARD LVCMOS33} [get_ports {LED[10]}]
set_property -dict {PACKAGE_PIN A2 IOSTANDARD LVCMOS33} [get_ports {LED[11]}]
set_property -dict {PACKAGE_PIN B3 IOSTANDARD LVCMOS33} [get_ports {LED[12]}]
set_property -dict {PACKAGE_PIN A3 IOSTANDARD LVCMOS33} [get_ports {LED[13]}]
set_property -dict {PACKAGE_PIN B4 IOSTANDARD LVCMOS33} [get_ports {LED[14]}]
set_property -dict {PACKAGE_PIN A4 IOSTANDARD LVCMOS33} [get_ports {LED[15]}]

# On-board Buttons (Boolean BTN[0..3]; BTNC dropped, CPU_RESETN = all 4 pressed)
# Bit order matches btns_raw = {0, BTNU, BTND, BTNL, BTNR}, so BTN[n] appears as btns bit n, as in mbc_wb_boolean.sv
set_property -dict {PACKAGE_PIN J2 IOSTANDARD LVCMOS33} [get_ports BTNR]
set_property -dict {PACKAGE_PIN J5 IOSTANDARD LVCMOS33} [get_ports BTNL]
set_property -dict {PACKAGE_PIN H2 IOSTANDARD LVCMOS33} [get_ports BTND]
set_property -dict {PACKAGE_PIN J1 IOSTANDARD LVCMOS33} [get_ports BTNU]

# On-board color LEDs
set_property -dict {PACKAGE_PIN V6 IOSTANDARD LVCMOS33} [get_ports LED16_R]
set_property -dict {PACKAGE_PIN V4 IOSTANDARD LVCMOS33} [get_ports LED16_G]
set_property -dict {PACKAGE_PIN U6 IOSTANDARD LVCMOS33} [get_ports LED16_B]
set_property -dict {PACKAGE_PIN U3 IOSTANDARD LVCMOS33} [get_ports LED17_R]
set_property -dict {PACKAGE_PIN V3 IOSTANDARD LVCMOS33} [get_ports LED17_G]
set_property -dict {PACKAGE_PIN V5 IOSTANDARD LVCMOS33} [get_ports LED17_B]

# On-board 7-Segment display 0 (upper 4 digits, AN[7:4])
set_property -dict {PACKAGE_PIN D5 IOSTANDARD LVCMOS33} [get_ports {AN[4]}]
set_property -dict {PACKAGE_PIN C4 IOSTANDARD LVCMOS33} [get_ports {AN[5]}]
set_property -dict {PACKAGE_PIN C7 IOSTANDARD LVCMOS33} [get_ports {AN[6]}]
set_property -dict {PACKAGE_PIN A8 IOSTANDARD LVCMOS33} [get_ports {AN[7]}]
set_property -dict {PACKAGE_PIN D7 IOSTANDARD LVCMOS33} [get_ports CA]
set_property -dict {PACKAGE_PIN C5 IOSTANDARD LVCMOS33} [get_ports CB]
set_property -dict {PACKAGE_PIN A5 IOSTANDARD LVCMOS33} [get_ports CC]
set_property -dict {PACKAGE_PIN B7 IOSTANDARD LVCMOS33} [get_ports CD]
set_property -dict {PACKAGE_PIN A7 IOSTANDARD LVCMOS33} [get_ports CE]
set_property -dict {PACKAGE_PIN D6 IOSTANDARD LVCMOS33} [get_ports CF]
set_property -dict {PACKAGE_PIN B5 IOSTANDARD LVCMOS33} [get_ports CG]
set_property -dict {PACKAGE_PIN A6 IOSTANDARD LVCMOS33} [get_ports DP]

# On-board 7-Segment display 1 (lower 4 digits, AN[3:0])
set_property -dict {PACKAGE_PIN H3 IOSTANDARD LVCMOS33} [get_ports {AN[0]}]
set_property -dict {PACKAGE_PIN J4 IOSTANDARD LVCMOS33} [get_ports {AN[1]}]
set_property -dict {PACKAGE_PIN F3 IOSTANDARD LVCMOS33} [get_ports {AN[2]}]
set_property -dict {PACKAGE_PIN E4 IOSTANDARD LVCMOS33} [get_ports {AN[3]}]
set_property -dict {PACKAGE_PIN F4 IOSTANDARD LVCMOS33} [get_ports CA1]
set_property -dict {PACKAGE_PIN J3 IOSTANDARD LVCMOS33} [get_ports CB1]
set_property -dict {PACKAGE_PIN D2 IOSTANDARD LVCMOS33} [get_ports CC1]
set_property -dict {PACKAGE_PIN C2 IOSTANDARD LVCMOS33} [get_ports CD1]
set_property -dict {PACKAGE_PIN B1 IOSTANDARD LVCMOS33} [get_ports CE1]
set_property -dict {PACKAGE_PIN H4 IOSTANDARD LVCMOS33} [get_ports CF1]
set_property -dict {PACKAGE_PIN D1 IOSTANDARD LVCMOS33} [get_ports CG1]
set_property -dict {PACKAGE_PIN C1 IOSTANDARD LVCMOS33} [get_ports DP1]

# UART (FPGA in = UART_TXD_IN, FPGA out = UART_RXD_OUT, same pins as mbv_wb_boolean.xdc)
set_property -dict {PACKAGE_PIN V12 IOSTANDARD LVCMOS33} [get_ports UART_TXD_IN]
set_property -dict {PACKAGE_PIN U11 IOSTANDARD LVCMOS33} [get_ports UART_RXD_OUT]

# BLE UART: no matching ports in the top level, so these stay commented out
#set_property -dict {PACKAGE_PIN G5 IOSTANDARD LVCMOS33} [get_ports {ble_uart_tx}]
#set_property -dict {PACKAGE_PIN F5 IOSTANDARD LVCMOS33} [get_ports {ble_uart_rx}]
#set_property -dict {PACKAGE_PIN H6 IOSTANDARD LVCMOS33} [get_ports {ble_uart_rts}]
#set_property -dict {PACKAGE_PIN G6 IOSTANDARD LVCMOS33} [get_ports {ble_uart_cts}]

## Pmod AD1 on PmodB (Nexys JA)
set_property -dict {PACKAGE_PIN B16 IOSTANDARD LVCMOS33} [get_ports AD1_CS_N]
set_property -dict {PACKAGE_PIN A16 IOSTANDARD LVCMOS33} [get_ports AD1_D0]
set_property -dict {PACKAGE_PIN B18 IOSTANDARD LVCMOS33} [get_ports AD1_SCK]


## ESP32 SPI on PmodA (Nexys JB)
set_property -dict {PACKAGE_PIN B13 IOSTANDARD LVCMOS33} [get_ports ESP32_CS_N]
set_property -dict {PACKAGE_PIN A13 IOSTANDARD LVCMOS33} [get_ports ESP32_MOSI]
set_property -dict {PACKAGE_PIN B14 IOSTANDARD LVCMOS33} [get_ports ESP32_MISO]
set_property -dict {PACKAGE_PIN A14 IOSTANDARD LVCMOS33} [get_ports ESP32_SCK]

# Keep each Pmod deselected while its SPI controller tri-states chip select (from nexys4DDR.xdc).
set_property PULLTYPE PULLUP [get_ports AD1_CS_N]
set_property PULLTYPE PULLUP [get_ports ESP32_CS_N]

# Four-cycle combinational luminosity calculation (from mbv_wb_boolean.xdc; not in nexys4DDR.xdc).
# Disabled because the Nexys-based wb_subsystem has no u_phyplnt, and empty get_cells lists make
# set_multicycle_path fail. Uncomment if your wb_subsystem contains u_phyplnt.
#
# Setup: 4 cycles
# Hold:  3 cycles
#set num_regs [get_cells -hier -filter #    {REF_NAME == FDRE && NAME =~ *u_phyplnt/numerator_snapshot_reg*}]
#set lux_regs [get_cells -hier -filter #    {REF_NAME == FDRE && NAME =~ *u_phyplnt/lux_value_reg*}]
#set_multicycle_path 4 -setup -end -from $num_regs -to $lux_regs
#set_multicycle_path 3 -hold -start -from $num_regs -to $lux_regs

set_property BITSTREAM.CONFIG.SPI_BUSWIDTH 1 [current_design]
set_property BITSTREAM.CONFIG.CONFIGRATE 33 [current_design]
