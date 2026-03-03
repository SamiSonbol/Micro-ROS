#!/bin/bash

#exit immediately on error
set -e
echo "Building Micro-ROS enviroment..."

#backing up the .bashrc file
cp ~/.bashrc ~/.bashrc.bak.$(date +%s)

#get absolute path of script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
echo "Micro-ROS enviroment directory has been identified as $SCRIPT_DIR"

#assign starting and ending marks to the code block. When updating or rebuilding, these will be used to determine where the outdated code block is.
STARTING_MARK="#=================Start of Micro-Ros Enviroment Code Block================"
ENDING_MARK="#==================END of Micro-Ros Enviroment Code Block=================="

#remove old block
if grep -qF "$STARTING_MARK" ~/.bashrc; then
    sed -i "/$STARTING_MARK/,/$ENDING_MARK/d" ~/.bashrc
    echo "Old Micro-ROS enviroment code was deleted from .bashrc file."
fi

#injecting new code block into the .bashrc file
cat <<EOF >> ~/.bashrc

$STARTING_MARK
#WARNING: do not delete or modify the starting and ending marks of the code block (not even the random dashes and lines) if you are planning on using the build_enviroment.sh script again. The script uses these marks to identify where the old code block is and delete it, then replace a new one in its place. If the script couldnt find where the marks are, it will append the new block to the .bashrc file and you will have 2 blocks with same variables but different values (very bad). In such a case (or any case of which you want to reset back everything to default), you can manually delete the code block from the .bashrc and then run the script.

#the path of the root directory that should contain all of the other needed repos and tools to build and run microROS applications for the raspberrypi pico
export MICROROS_PATH="$SCRIPT_DIR"

#the path of the pico-sdk root directory, the path to the directory of the needed compiler, the path to the file which tells the compiler how to build the code for the pi pico. This file is used as an argument when calling cmake and without it the project cannot be built.
export PICO_SDK_PATH="\$MICROROS_PATH/pico-sdk"
export PICO_TOOLCHAIN_PATH="\$MICROROS_PATH/toolchain-compiler"
export PICO_SDK_TOOLCHAIN_FILE="\$PICO_SDK_PATH/cmake/preload/toolchains/pico_arm_cortex_m0plus_gcc.cmake"

#PICOTOOL_FETCH_FROM_GIT_PATH is the variable needed by micro_ros_raspberrypi_pico to build correctly, its the path of the picotool root directory.
export PICOTOOL_FETCH_FROM_GIT_PATH="\$MICROROS_PATH/picotool"

#path to the root directory of the micro_ros_raspberrypi_pico
export MICRO_ROS_PICO_SDK_PATH="\$MICROROS_PATH/micro_ros_raspberrypi_pico_sdk"

#starts the agent micro ros agent in uart mode, which is responsible to transfer data from decive running micro ros to device running ros2 jazzy using usb
function run_micro_ros_agent_uart() {
  sudo docker run -it --rm -v /dev:/dev --privileged --net=host microros/micro-ros-agent:jazzy serial --dev /dev/ttyACM0 -b 115200
}

#starts the agent micro ros agent in udp mode, which is responsible to transfer data from decive running micro ros to device running ros2 jazzy using wifi
function run_micro_ros_agent_udp() {
  sudo docker run -it --rm --net=host microros/micro-ros-agent:jazzy udp4 --port 8888 -v6
}

#correctly shutsdown all instances of micro ros agent(using Cntrl+C doesnt always shut the container down, this causes the agent to run but never recieve any data)
function shutdown_micro_ros_agent_raspberrypi_pico() {
  container_ids=\$(sudo docker ps --filter "ancestor=microros/micro-ros-agent:jazzy" --format "{{.ID}}")

  if [ -z "\$container_ids" ]; then
    echo "No micro-ROS agent for Raspberry Pi Pico is active!"
    return
  fi

  echo "Stopping micro-ROS agent containers..."
  for id in \$container_ids; do
    echo "  → Stopping container $id"
    sudo docker stop "\$id"
  done

  echo "All micro-ROS agent containers for Raspberry Pi Pico have been shutdown."
}

#screens data from pi pico using usb
function screen_raspberrypi_pico {
   screen /dev/ttyACM0 115200
}

#screens data from inputted usb device
function screen_usb_device() {
  sudo screen /dev/ttyUSB0 115200
}

#loads the compiled code (.uf2 file) to the pi pico, this function is just a wrapper function to the one that comes with picotool
function flash_raspberrypi_pico() {
  local file_path="\$1"
  sudo "\$PICOTOOL_FETCH_FROM_GIT_PATH/build/picotool" load "\$file_path" -f
}

#reboots the pi pico without having to physically remove it from power, also wrapper function of another functon in picotool
function reboot_raspberrypi_pico() {
  echo "Rebooting Raspberry Pi Pico..."
  sudo "\$PICOTOOL_FETCH_FROM_GIT_PATH/build/picotool" reboot -f
  echo "Rebooting complete"
}

$ENDING_MARK
EOF
echo ".bashrc file was successfully updated with new Micro-ROS enviroment code."

#since we have edited the .bashrc with new variables, the current shell wich this script is running in wouldnt be able to see the new changes; hence, we need to temporarily export these variables right now so we can directly build picotool and micro_ros_raspberrypi_pico_sdk
export MICROROS_PATH="$SCRIPT_DIR"
export PICO_SDK_PATH="$MICROROS_PATH/pico-sdk"
export PICO_TOOLCHAIN_PATH="$MICROROS_PATH/toolchain-compiler"
export PICO_SDK_TOOLCHAIN_FILE="$PICO_SDK_PATH/cmake/preload/toolchains/pico_arm_cortex_m0plus_gcc.cmake"
export PICOTOOL_FETCH_FROM_GIT_PATH="$MICROROS_PATH/picotool"

#building picotool
echo "Building picotool..."
cd picotool
if [ -d "build" ]; then
    rm -rf "build"
fi
mkdir build
cd build
cmake ..
make
cd ../..
echo "picotool was successfully built."

#building micro_ros_raspberrypi_pico_sdk
echo "Building micro_ros_raspberrypi_pico_sdk..."
cd micro_ros_raspberrypi_pico_sdk
if [ -d "build" ]; then
    rm -rf "build"
fi
mkdir build
cd build
cmake ..
make
cd ../..
echo "micro_ros_raspberrypi_pico_sdk was built successfully."

echo "Micro-ROS enviroment was successfully built."

