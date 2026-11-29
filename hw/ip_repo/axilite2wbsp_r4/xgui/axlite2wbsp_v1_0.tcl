# Definitional proc to organize widgets for parameters.
proc init_gui { IPINST } {
  ipgui::add_param $IPINST -name "Component_Name"
  #Adding Page
  set Page_0 [ipgui::add_page $IPINST -name "Page 0"]
  ipgui::add_param $IPINST -name "C_AXI_ADDR_WIDTH" -parent ${Page_0}
  ipgui::add_param $IPINST -name "C_AXI_DATA_WIDTH" -parent ${Page_0}
  ipgui::add_param $IPINST -name "F_MAXDELAY" -parent ${Page_0}
  ipgui::add_param $IPINST -name "F_MAXSTALL" -parent ${Page_0}
  ipgui::add_param $IPINST -name "LGFIFO" -parent ${Page_0}


}

proc update_PARAM_VALUE.C_AXI_ADDR_WIDTH { PARAM_VALUE.C_AXI_ADDR_WIDTH } {
	# Procedure called to update C_AXI_ADDR_WIDTH when any of the dependent parameters in the arguments change
}

proc validate_PARAM_VALUE.C_AXI_ADDR_WIDTH { PARAM_VALUE.C_AXI_ADDR_WIDTH } {
	# Procedure called to validate C_AXI_ADDR_WIDTH
	return true
}

proc update_PARAM_VALUE.C_AXI_DATA_WIDTH { PARAM_VALUE.C_AXI_DATA_WIDTH } {
	# Procedure called to update C_AXI_DATA_WIDTH when any of the dependent parameters in the arguments change
}

proc validate_PARAM_VALUE.C_AXI_DATA_WIDTH { PARAM_VALUE.C_AXI_DATA_WIDTH } {
	# Procedure called to validate C_AXI_DATA_WIDTH
	return true
}

proc update_PARAM_VALUE.F_MAXDELAY { PARAM_VALUE.F_MAXDELAY } {
	# Procedure called to update F_MAXDELAY when any of the dependent parameters in the arguments change
}

proc validate_PARAM_VALUE.F_MAXDELAY { PARAM_VALUE.F_MAXDELAY } {
	# Procedure called to validate F_MAXDELAY
	return true
}

proc update_PARAM_VALUE.F_MAXSTALL { PARAM_VALUE.F_MAXSTALL } {
	# Procedure called to update F_MAXSTALL when any of the dependent parameters in the arguments change
}

proc validate_PARAM_VALUE.F_MAXSTALL { PARAM_VALUE.F_MAXSTALL } {
	# Procedure called to validate F_MAXSTALL
	return true
}

proc update_PARAM_VALUE.LGFIFO { PARAM_VALUE.LGFIFO } {
	# Procedure called to update LGFIFO when any of the dependent parameters in the arguments change
}

proc validate_PARAM_VALUE.LGFIFO { PARAM_VALUE.LGFIFO } {
	# Procedure called to validate LGFIFO
	return true
}


proc update_MODELPARAM_VALUE.C_AXI_ADDR_WIDTH { MODELPARAM_VALUE.C_AXI_ADDR_WIDTH PARAM_VALUE.C_AXI_ADDR_WIDTH } {
	# Procedure called to set VHDL generic/Verilog parameter value(s) based on TCL parameter value
	set_property value [get_property value ${PARAM_VALUE.C_AXI_ADDR_WIDTH}] ${MODELPARAM_VALUE.C_AXI_ADDR_WIDTH}
}

proc update_MODELPARAM_VALUE.LGFIFO { MODELPARAM_VALUE.LGFIFO PARAM_VALUE.LGFIFO } {
	# Procedure called to set VHDL generic/Verilog parameter value(s) based on TCL parameter value
	set_property value [get_property value ${PARAM_VALUE.LGFIFO}] ${MODELPARAM_VALUE.LGFIFO}
}

proc update_MODELPARAM_VALUE.F_MAXSTALL { MODELPARAM_VALUE.F_MAXSTALL PARAM_VALUE.F_MAXSTALL } {
	# Procedure called to set VHDL generic/Verilog parameter value(s) based on TCL parameter value
	set_property value [get_property value ${PARAM_VALUE.F_MAXSTALL}] ${MODELPARAM_VALUE.F_MAXSTALL}
}

proc update_MODELPARAM_VALUE.F_MAXDELAY { MODELPARAM_VALUE.F_MAXDELAY PARAM_VALUE.F_MAXDELAY } {
	# Procedure called to set VHDL generic/Verilog parameter value(s) based on TCL parameter value
	set_property value [get_property value ${PARAM_VALUE.F_MAXDELAY}] ${MODELPARAM_VALUE.F_MAXDELAY}
}

proc update_MODELPARAM_VALUE.C_AXI_DATA_WIDTH { MODELPARAM_VALUE.C_AXI_DATA_WIDTH PARAM_VALUE.C_AXI_DATA_WIDTH } {
	# Procedure called to set VHDL generic/Verilog parameter value(s) based on TCL parameter value
	set_property value [get_property value ${PARAM_VALUE.C_AXI_DATA_WIDTH}] ${MODELPARAM_VALUE.C_AXI_DATA_WIDTH}
}

