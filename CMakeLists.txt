cmake_minimum_required(VERSION 3.8)
project(studica_ros2_control)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(studica_drivers REQUIRED)

# Keep the accessory messages available on development PCs even when the VMXPi
# SDK is absent. Hardware libraries and the container are built only when the
# real studica_drivers target is available.
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/DutyCycleEncoderMsg.msg"
  "msg/EncoderMsg.msg"
  "msg/ParsecZoneMsg.msg"
  "srv/SetData.srv"
  DEPENDENCIES std_msgs
)
rosidl_get_typesupport_target(cpp_typesupport_target
  "${PROJECT_NAME}" "rosidl_typesupport_cpp")

get_target_property(STUDICA_DRIVERS_TARGET_TYPE
  studica_drivers::studica_drivers TYPE)
set(STUDICA_CONTROL_WITH_HARDWARE TRUE)
if(STUDICA_DRIVERS_TARGET_TYPE STREQUAL "INTERFACE_LIBRARY")
  message(STATUS
    "studica_drivers is in stub mode; skipping VMXPi accessory libraries and executable")
  set(STUDICA_CONTROL_WITH_HARDWARE FALSE)
endif()

set(accessory_dependencies
  rclcpp
  rclcpp_components
  sensor_msgs
  std_msgs
)

set(accessory_include_dirs
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

set(accessory_component_targets)

if(STUDICA_CONTROL_WITH_HARDWARE)
  macro(add_studica_accessory target source plugin_class)
    add_library(${target} SHARED ${source})
    target_compile_features(${target} PUBLIC cxx_std_17)
    target_include_directories(${target} PUBLIC
      ${accessory_include_dirs}
      ${CMAKE_CURRENT_BINARY_DIR}/rosidl_generator_cpp
    )
    ament_target_dependencies(${target} ${accessory_dependencies})
    target_link_libraries(${target}
      studica_drivers::studica_drivers
      "${cpp_typesupport_target}"
    )
    rclcpp_components_register_nodes(${target} "${plugin_class}")
    list(APPEND accessory_component_targets ${target})
  endmacro()

  add_studica_accessory(cobra_component
    src/components/cobra_component.cpp studica_ros2_control::Cobra)
  add_studica_accessory(dc_encoder_component
    src/components/dc_encoder_component.cpp studica_ros2_control::DutyCycleEncoder)
  add_studica_accessory(dio_component
    src/components/dio_component.cpp studica_ros2_control::DIO)
  add_studica_accessory(encoder_component
    src/components/encoder_component.cpp studica_ros2_control::Encoder)
  add_studica_accessory(imu_component
    src/components/imu_component.cpp studica_ros2_control::Imu)
  add_studica_accessory(light_tower_component
    src/components/light_tower_component.cpp studica_ros2_control::LightTower)
  add_studica_accessory(parsec_component
    src/components/parsec_component.cpp studica_ros2_control::Parsec)
  add_studica_accessory(power_component
    src/components/power_component.cpp studica_ros2_control::Power)
  add_studica_accessory(servo_component
    src/components/servo_component.cpp studica_ros2_control::Servo)
  add_studica_accessory(sharp_component
    src/components/sharp_component.cpp studica_ros2_control::Sharp)
  add_studica_accessory(ultrasonic_component
    src/components/ultrasonic_component.cpp studica_ros2_control::Ultrasonic)

  add_executable(accessory_container src/accessory_container.cpp)
  target_compile_features(accessory_container PUBLIC cxx_std_17)
  target_include_directories(accessory_container PUBLIC
    ${accessory_include_dirs}
    ${CMAKE_CURRENT_BINARY_DIR}/rosidl_generator_cpp
  )
  ament_target_dependencies(accessory_container ${accessory_dependencies})
  target_link_libraries(accessory_container
    ${accessory_component_targets}
    studica_drivers::studica_drivers
    "${cpp_typesupport_target}"
  )

  install(TARGETS
    ${accessory_component_targets}
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
  )
  install(TARGETS accessory_container
    DESTINATION lib/${PROJECT_NAME}
  )
endif()

install(DIRECTORY include/${PROJECT_NAME}/
  DESTINATION include/${PROJECT_NAME}
)
install(DIRECTORY launch config
  DESTINATION share/${PROJECT_NAME}
  PATTERN "__pycache__" EXCLUDE
  PATTERN "*.pyc" EXCLUDE
)

if(BUILD_TESTING)
  find_package(ament_cmake_pytest REQUIRED)
  find_package(ament_lint_auto REQUIRED)
  find_package(ament_lint_common REQUIRED)
  set(ament_cmake_flake8_CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/.flake8")
  set(AMENT_LINT_AUTO_EXCLUDE
    ament_cmake_copyright
    ament_cmake_cpplint
    ament_cmake_uncrustify
  )
  ament_add_pytest_test(accessory_configuration_test
    test/test_accessory_configuration.py)
  ament_lint_auto_find_test_dependencies()
endif()

ament_export_include_directories(include)
if(STUDICA_CONTROL_WITH_HARDWARE)
  ament_export_libraries(${accessory_component_targets})
endif()
ament_export_dependencies(
  rclcpp
  rclcpp_components
  rosidl_default_runtime
  sensor_msgs
  std_msgs
  studica_drivers
)

ament_package()
