//Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
//Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
//--------------------------------------------------------------------------------
//Tool Version: Vivado v.2025.1 (lin64) Build 6140274 Wed May 21 22:58:25 MDT 2025
//Date        : Sat Nov 28 20:37:40 2026
//Host        : sonOfAnton running 64-bit Ubuntu 24.04.2 LTS
//Command     : generate_target embsys_wrapper.bd
//Design      : embsys_wrapper
//Purpose     : IP block netlist
//--------------------------------------------------------------------------------
`timescale 1 ps / 1 ps

module embsys_wrapper
   (m_wb_ack_0,
    m_wb_adr_0,
    m_wb_cyc_0,
    m_wb_dat_r_0,
    m_wb_dat_w_0,
    m_wb_err_0,
    m_wb_reset_0,
    m_wb_sel_0,
    m_wb_stall_0,
    m_wb_stb_0,
    m_wb_we_0,
    spi_rtl_0_io0_io,
    spi_rtl_0_io1_io,
    spi_rtl_0_sck_io,
    spi_rtl_0_ss_io,
    spi_rtl_1_io0_io,
    spi_rtl_1_io1_io,
    spi_rtl_1_sck_io,
    spi_rtl_1_ss_io,
    sysclk,
    sysreset_n,
    uart_rtl_0_rxd,
    uart_rtl_0_txd,
    wb_irq0,
    wb_irq1);
  input m_wb_ack_0;
  output [25:0]m_wb_adr_0;
  output m_wb_cyc_0;
  input [31:0]m_wb_dat_r_0;
  output [31:0]m_wb_dat_w_0;
  input m_wb_err_0;
  output m_wb_reset_0;
  output [3:0]m_wb_sel_0;
  input m_wb_stall_0;
  output m_wb_stb_0;
  output m_wb_we_0;
  inout spi_rtl_0_io0_io;
  inout spi_rtl_0_io1_io;
  inout spi_rtl_0_sck_io;
  inout [0:0]spi_rtl_0_ss_io;
  inout spi_rtl_1_io0_io;
  inout spi_rtl_1_io1_io;
  inout spi_rtl_1_sck_io;
  inout [0:0]spi_rtl_1_ss_io;
  input sysclk;
  input sysreset_n;
  input uart_rtl_0_rxd;
  output uart_rtl_0_txd;
  input [0:0]wb_irq0;
  input [0:0]wb_irq1;

  wire m_wb_ack_0;
  wire [25:0]m_wb_adr_0;
  wire m_wb_cyc_0;
  wire [31:0]m_wb_dat_r_0;
  wire [31:0]m_wb_dat_w_0;
  wire m_wb_err_0;
  wire m_wb_reset_0;
  wire [3:0]m_wb_sel_0;
  wire m_wb_stall_0;
  wire m_wb_stb_0;
  wire m_wb_we_0;
  wire spi_rtl_0_io0_i;
  wire spi_rtl_0_io0_io;
  wire spi_rtl_0_io0_o;
  wire spi_rtl_0_io0_t;
  wire spi_rtl_0_io1_i;
  wire spi_rtl_0_io1_io;
  wire spi_rtl_0_io1_o;
  wire spi_rtl_0_io1_t;
  wire spi_rtl_0_sck_i;
  wire spi_rtl_0_sck_io;
  wire spi_rtl_0_sck_o;
  wire spi_rtl_0_sck_t;
  wire [0:0]spi_rtl_0_ss_i_0;
  wire [0:0]spi_rtl_0_ss_io_0;
  wire [0:0]spi_rtl_0_ss_o_0;
  wire spi_rtl_0_ss_t;
  wire spi_rtl_1_io0_i;
  wire spi_rtl_1_io0_io;
  wire spi_rtl_1_io0_o;
  wire spi_rtl_1_io0_t;
  wire spi_rtl_1_io1_i;
  wire spi_rtl_1_io1_io;
  wire spi_rtl_1_io1_o;
  wire spi_rtl_1_io1_t;
  wire spi_rtl_1_sck_i;
  wire spi_rtl_1_sck_io;
  wire spi_rtl_1_sck_o;
  wire spi_rtl_1_sck_t;
  wire [0:0]spi_rtl_1_ss_i_0;
  wire [0:0]spi_rtl_1_ss_io_0;
  wire [0:0]spi_rtl_1_ss_o_0;
  wire spi_rtl_1_ss_t;
  wire sysclk;
  wire sysreset_n;
  wire uart_rtl_0_rxd;
  wire uart_rtl_0_txd;
  wire [0:0]wb_irq0;
  wire [0:0]wb_irq1;

  embsys embsys_i
       (.m_wb_ack_0(m_wb_ack_0),
        .m_wb_adr_0(m_wb_adr_0),
        .m_wb_cyc_0(m_wb_cyc_0),
        .m_wb_dat_r_0(m_wb_dat_r_0),
        .m_wb_dat_w_0(m_wb_dat_w_0),
        .m_wb_err_0(m_wb_err_0),
        .m_wb_reset_0(m_wb_reset_0),
        .m_wb_sel_0(m_wb_sel_0),
        .m_wb_stall_0(m_wb_stall_0),
        .m_wb_stb_0(m_wb_stb_0),
        .m_wb_we_0(m_wb_we_0),
        .spi_rtl_0_io0_i(spi_rtl_0_io0_i),
        .spi_rtl_0_io0_o(spi_rtl_0_io0_o),
        .spi_rtl_0_io0_t(spi_rtl_0_io0_t),
        .spi_rtl_0_io1_i(spi_rtl_0_io1_i),
        .spi_rtl_0_io1_o(spi_rtl_0_io1_o),
        .spi_rtl_0_io1_t(spi_rtl_0_io1_t),
        .spi_rtl_0_sck_i(spi_rtl_0_sck_i),
        .spi_rtl_0_sck_o(spi_rtl_0_sck_o),
        .spi_rtl_0_sck_t(spi_rtl_0_sck_t),
        .spi_rtl_0_ss_i(spi_rtl_0_ss_i_0),
        .spi_rtl_0_ss_o(spi_rtl_0_ss_o_0),
        .spi_rtl_0_ss_t(spi_rtl_0_ss_t),
        .spi_rtl_1_io0_i(spi_rtl_1_io0_i),
        .spi_rtl_1_io0_o(spi_rtl_1_io0_o),
        .spi_rtl_1_io0_t(spi_rtl_1_io0_t),
        .spi_rtl_1_io1_i(spi_rtl_1_io1_i),
        .spi_rtl_1_io1_o(spi_rtl_1_io1_o),
        .spi_rtl_1_io1_t(spi_rtl_1_io1_t),
        .spi_rtl_1_sck_i(spi_rtl_1_sck_i),
        .spi_rtl_1_sck_o(spi_rtl_1_sck_o),
        .spi_rtl_1_sck_t(spi_rtl_1_sck_t),
        .spi_rtl_1_ss_i(spi_rtl_1_ss_i_0),
        .spi_rtl_1_ss_o(spi_rtl_1_ss_o_0),
        .spi_rtl_1_ss_t(spi_rtl_1_ss_t),
        .sysclk(sysclk),
        .sysreset_n(sysreset_n),
        .uart_rtl_0_rxd(uart_rtl_0_rxd),
        .uart_rtl_0_txd(uart_rtl_0_txd),
        .wb_irq0(wb_irq0),
        .wb_irq1(wb_irq1));
  IOBUF spi_rtl_0_io0_iobuf
       (.I(spi_rtl_0_io0_o),
        .IO(spi_rtl_0_io0_io),
        .O(spi_rtl_0_io0_i),
        .T(spi_rtl_0_io0_t));
  IOBUF spi_rtl_0_io1_iobuf
       (.I(spi_rtl_0_io1_o),
        .IO(spi_rtl_0_io1_io),
        .O(spi_rtl_0_io1_i),
        .T(spi_rtl_0_io1_t));
  IOBUF spi_rtl_0_sck_iobuf
       (.I(spi_rtl_0_sck_o),
        .IO(spi_rtl_0_sck_io),
        .O(spi_rtl_0_sck_i),
        .T(spi_rtl_0_sck_t));
  IOBUF spi_rtl_0_ss_iobuf_0
       (.I(spi_rtl_0_ss_o_0),
        .IO(spi_rtl_0_ss_io[0]),
        .O(spi_rtl_0_ss_i_0),
        .T(spi_rtl_0_ss_t));
  IOBUF spi_rtl_1_io0_iobuf
       (.I(spi_rtl_1_io0_o),
        .IO(spi_rtl_1_io0_io),
        .O(spi_rtl_1_io0_i),
        .T(spi_rtl_1_io0_t));
  IOBUF spi_rtl_1_io1_iobuf
       (.I(spi_rtl_1_io1_o),
        .IO(spi_rtl_1_io1_io),
        .O(spi_rtl_1_io1_i),
        .T(spi_rtl_1_io1_t));
  IOBUF spi_rtl_1_sck_iobuf
       (.I(spi_rtl_1_sck_o),
        .IO(spi_rtl_1_sck_io),
        .O(spi_rtl_1_sck_i),
        .T(spi_rtl_1_sck_t));
  IOBUF spi_rtl_1_ss_iobuf_0
       (.I(spi_rtl_1_ss_o_0),
        .IO(spi_rtl_1_ss_io[0]),
        .O(spi_rtl_1_ss_i_0),
        .T(spi_rtl_1_ss_t));
endmodule
