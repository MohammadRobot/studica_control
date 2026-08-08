#include <cstdio>
#include <exception>
#include <memory>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"

#include "studica_ros2_control/cobra_component.h"
#include "studica_ros2_control/dc_encoder_component.h"
#include "studica_ros2_control/dio_component.h"
#include "studica_ros2_control/encoder_component.h"
#include "studica_ros2_control/imu_component.h"
#include "studica_ros2_control/light_tower_component.h"
#include "studica_ros2_control/parsec_component.h"
#include "studica_ros2_control/power_component.h"
#include "studica_ros2_control/servo_component.h"
#include "studica_ros2_control/sharp_component.h"
#include "studica_ros2_control/ultrasonic_component.h"
#include "VMXPi.h"

class AccessoryContainer : public rclcpp::Node
{
public:
  AccessoryContainer()
  : Node("accessory_container"),
    vmx_(std::make_shared<VMXPi>(true, 50)),
    executor_(std::make_shared<rclcpp::executors::MultiThreadedExecutor>())
  {
  }

  bool initialize()
  {
    declare_enabled_parameters();

    if (!vmx_ || !vmx_->IsOpen()) {
      RCLCPP_FATAL(
        get_logger(),
        "Unable to initialize VMXPi hardware. Run as root on a VMXPi and ensure pigpio is available.");
      return false;
    }

    try {
      if (enabled("power")) {
        component_nodes_.push_back(studica_ros2_control::Power::initialize(this, vmx_));
      }
      if (enabled("cobra")) {
        append(studica_ros2_control::Cobra::initialize(this, vmx_));
      }
      if (enabled("duty_cycle")) {
        append(studica_ros2_control::DutyCycleEncoder::initialize(this, vmx_));
      }
      if (enabled("dio")) {
        append(studica_ros2_control::DIO::initialize(this, vmx_));
      }
      if (enabled("encoder")) {
        append(studica_ros2_control::Encoder::initialize(this, vmx_));
      }
      if (enabled("imu")) {
        component_nodes_.push_back(studica_ros2_control::Imu::initialize(this, vmx_));
      }
      if (enabled("light_tower")) {
        component_nodes_.push_back(studica_ros2_control::LightTower::initialize(this, vmx_));
      }
      if (enabled("parsec")) {
        append(studica_ros2_control::Parsec::initialize(this, vmx_));
      }
      if (enabled("servo")) {
        append(studica_ros2_control::Servo::initialize(this, vmx_));
      }
      if (enabled("sharp")) {
        append(studica_ros2_control::Sharp::initialize(this, vmx_));
      }
      if (enabled("ultrasonic")) {
        append(studica_ros2_control::Ultrasonic::initialize(this, vmx_));
      }
    } catch (const std::exception & error) {
      RCLCPP_FATAL(get_logger(), "Accessory initialization failed: %s", error.what());
      return false;
    }

    for (const auto & node : component_nodes_) {
      executor_->add_node(node);
    }

    RCLCPP_INFO(
      get_logger(), "Accessory container ready with %zu component node(s)", component_nodes_.size());
    return true;
  }

  void run()
  {
    executor_->add_node(shared_from_this());
    executor_->spin();
  }

private:
  void declare_enabled_parameters()
  {
    declare_parameter<bool>("power.enabled", true);
    declare_parameter<bool>("cobra.enabled", false);
    declare_parameter<bool>("duty_cycle.enabled", false);
    declare_parameter<bool>("dio.enabled", false);
    declare_parameter<bool>("encoder.enabled", false);
    declare_parameter<bool>("imu.enabled", false);
    declare_parameter<bool>("light_tower.enabled", false);
    declare_parameter<bool>("parsec.enabled", false);
    declare_parameter<bool>("servo.enabled", false);
    declare_parameter<bool>("sharp.enabled", false);
    declare_parameter<bool>("ultrasonic.enabled", false);
  }

  bool enabled(const std::string & component) const
  {
    return get_parameter(component + ".enabled").as_bool();
  }

  void append(const std::vector<std::shared_ptr<rclcpp::Node>> & nodes)
  {
    component_nodes_.insert(component_nodes_.end(), nodes.begin(), nodes.end());
  }

  std::shared_ptr<VMXPi> vmx_;
  std::shared_ptr<rclcpp::executors::MultiThreadedExecutor> executor_;
  std::vector<std::shared_ptr<rclcpp::Node>> component_nodes_;
};

int main(int argc, char * argv[])
{
  setvbuf(stdout, nullptr, _IONBF, BUFSIZ);
  rclcpp::init(argc, argv);

  auto container = std::make_shared<AccessoryContainer>();
  const bool initialized = container->initialize();
  if (initialized) {
    container->run();
  }

  rclcpp::shutdown();
  return initialized ? 0 : 1;
}
