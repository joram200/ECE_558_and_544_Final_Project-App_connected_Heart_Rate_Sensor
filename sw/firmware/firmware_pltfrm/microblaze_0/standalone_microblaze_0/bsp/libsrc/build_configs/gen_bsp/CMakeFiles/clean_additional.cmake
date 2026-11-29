# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "")
  file(REMOVE_RECURSE
  "/home/matthew/ECE_558_and_544_Final_Project-App_connected_Heart_Rate_Sensor/sw/firmware/firmware_pltfrm/microblaze_0/standalone_microblaze_0/bsp/include/sleep.h"
  "/home/matthew/ECE_558_and_544_Final_Project-App_connected_Heart_Rate_Sensor/sw/firmware/firmware_pltfrm/microblaze_0/standalone_microblaze_0/bsp/include/xiltimer.h"
  "/home/matthew/ECE_558_and_544_Final_Project-App_connected_Heart_Rate_Sensor/sw/firmware/firmware_pltfrm/microblaze_0/standalone_microblaze_0/bsp/include/xtimer_config.h"
  "/home/matthew/ECE_558_and_544_Final_Project-App_connected_Heart_Rate_Sensor/sw/firmware/firmware_pltfrm/microblaze_0/standalone_microblaze_0/bsp/lib/libxiltimer.a"
  )
endif()
