# 2026-12-04T19:13:17.834020
import vitis

client = vitis.create_client()
client.set_workspace(path="firmware")

platform = client.get_component(name="firmware_pltfrm")
status = platform.build()

comp = client.get_component(name="firmware_app")
comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

