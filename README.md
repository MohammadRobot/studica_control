# Studica ROS 2 Accessories

`studica_ros2_control` provides optional ROS 2 nodes for accessories connected
to a Studica VMXPi. It is intentionally **not** a drivetrain controller.

Robot motion, wheel encoders, odometry, and `/cmd_vel` belong to the
`ros2_control` hardware stack in `studica_vmxpi_ros2`. Keeping one owner for the
motors prevents competing commands and makes the classroom project safer.

## Included accessories

| Accessory | Main ROS interface |
| --- | --- |
| Power monitor | `/battery_state` (`sensor_msgs/msg/BatteryState`) |
| VMX IMU | Configurable `sensor_msgs/msg/Imu` topic |
| Cobra | Voltage topic and command service |
| Duty-cycle encoder | `DutyCycleEncoderMsg` topic |
| Quadrature encoder | `EncoderMsg` topic |
| DIO | `std_msgs/msg/Bool` topic and command service |
| Light Tower | State topic and command service |
| Parsec | Range, zones, grid, and point-cloud topics |
| Servo | Angle topic and command service |
| Sharp IR | `sensor_msgs/msg/Range` topic |
| Ultrasonic | `sensor_msgs/msg/Range` topic |

Titan motor control, differential/mecanum drive nodes, custom gamepad control,
mapping, and navigation are not part of this package. Use the standard
controllers and course launches supplied by `studica_vmxpi_ros2`.

## Build

```bash
cd <workspace>
source /opt/ros/humble/setup.bash
colcon build --symlink-install \
  --packages-select studica_drivers studica_ros2_control
source install/setup.bash
```

On a normal development PC, `studica_drivers` enters stub mode. This package
still builds its messages and service types, but skips the VMXPi-only libraries
and executable. That is expected and safe.

## Configure accessories

Copy the installed example into your own robot configuration:

```bash
mkdir -p <workspace>/robot_config
cp <workspace>/src/studica_ros2_control/config/accessories.yaml \
  <workspace>/robot_config/accessories.yaml
```

Edit the copy and set `enabled: true` only for accessories that are connected.
The power monitor is the only component enabled in the example. Pin numbers,
ports, CAN IDs, and topic names are all kept in the YAML file.

Do not enable this package's IMU when another hardware plugin already owns the
VMX IMU.

## Start on a VMXPi

VMXPi hardware access normally requires root privileges. From the robot:

```bash
sudo -E bash -lc '
cd <workspace>
source /opt/ros/humble/setup.bash
source install/setup.bash
export LD_LIBRARY_PATH="${LD_LIBRARY_PATH}:/usr/local/lib/vmxpi"
ros2 launch studica_ros2_control accessories.launch.py \
  params_file:=<workspace>/robot_config/accessories.yaml
'
```

The launch starts one `accessory_container` process and creates a child node for
each enabled accessory. It never commands a drive motor.

## Check data

```bash
ros2 node list
ros2 topic list
ros2 topic echo /battery_state --once
ros2 topic hz /imu
```

The accessory `/imu` message follows REP-145. Angular velocity and linear
acceleration use the `imu_link` sensor axes; acceleration is converted from g
to m/s^2 and includes gravity. Gravity-corrected VMX world acceleration is not
published in this sensor-frame message.

Use `ros2 topic info <topic> -v` to see the exact message type and publisher.
Only check topics for accessories enabled in your YAML file.

## Command services

Accessories that accept commands use `studica_ros2_control/srv/SetData`:

```text
string params
int32 index
---
bool success
string message
```

For example, read a Cobra voltage:

```bash
ros2 service call /cobra_cmd studica_ros2_control/srv/SetData \
  "{params: get_voltage, index: 0}"
```

The `params` values are accessory-specific. Inspect available services before
calling one:

```bash
ros2 service list -t
ros2 service type /cobra_cmd
```

## Troubleshooting

- `permission to run this program`: start the VMXPi process with `sudo`.
- `Error initializing pigpio`: another VMX process may be running, or the
  process lacks hardware permission. Stop the duplicate process before retrying.
- Executable missing on a PC: the package was built in safe stub mode; run the
  executable only on a VMXPi with the vendor SDK installed.
- Topic missing: confirm the accessory is enabled and its pin/port is correct,
  then read the `accessory_container` startup log.

## License and attribution

This package is Apache-2.0 licensed. Portions are derived from the
[Studica Robotics ROS2 project](https://github.com/Studica-Robotics/ROS2).
