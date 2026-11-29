# 2026-11-28T18:28:48.758319
import vitis

client = vitis.create_client()
client.set_workspace(path="firmware")

advanced_options = client.create_advanced_options_dict(dt_overlay="0")

platform = client.create_platform_component(name = "firmware_pltfrm",hw_design = "$COMPONENT_LOCATION/../../../hw/final_project/mbc_wb_nexys4DDR.xsa",os = "standalone",cpu = "microblaze_0",domain_name = "standalone_microblaze_0",generate_dtb = False,advanced_options = advanced_options,compiler = "gcc")

platform = client.get_component(name="firmware_pltfrm")
domain = platform.get_domain(name="standalone_microblaze_0")

status = domain.set_config(option = "lib", param = "XILTIMER_tick_timer", value = "axi_timer_1", lib_name="xiltimer")

status = domain.regenerate()

status = platform.build()

comp = client.create_app_component(name="firmware_app",platform = "$COMPONENT_LOCATION/../firmware_pltfrm/export/firmware_pltfrm/firmware_pltfrm.xpfm",domain = "standalone_microblaze_0")

comp = client.get_component(name="firmware_app")
status = comp.import_files(from_loc="", files=["/home/matthew/ECE_558_and_544_Final_Project-App_connected_Heart_Rate_Sensor/sw/firmware/mbc_wb_drivers"])

status = platform.update_hw(hw_design = "$COMPONENT_LOCATION/../../../hw/final_project/mbc_wb_nexys4DDR.xsa")

status = platform.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

