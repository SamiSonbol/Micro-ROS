# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico-sdk/tools/pioasm"
  "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico_w_libraries/build/pioasm"
  "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico_w_libraries/build/pioasm-install"
  "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico_w_libraries/build/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/tmp"
  "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico_w_libraries/build/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src/pioasmBuild-stamp"
  "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico_w_libraries/build/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src"
  "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico_w_libraries/build/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src/pioasmBuild-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico_w_libraries/build/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src/pioasmBuild-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/mnt/82F461BDF461B3D7/ROS2_WORKSPACE/Micro-ROS/pico_w_libraries/build/pico-sdk/src/rp2_common/pico_cyw43_driver/pioasm/src/pioasmBuild-stamp${cfgdir}") # cfgdir has leading slash
endif()
