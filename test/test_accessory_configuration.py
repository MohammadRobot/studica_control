from pathlib import Path

import yaml


PACKAGE_ROOT = Path(__file__).resolve().parents[1]


def test_example_has_only_supported_accessories():
    data = yaml.safe_load((PACKAGE_ROOT / "config" / "accessories.yaml").read_text())
    parameters = data["accessory_container"]["ros__parameters"]

    assert set(parameters) == {
        "cobra",
        "dio",
        "duty_cycle",
        "encoder",
        "imu",
        "light_tower",
        "parsec",
        "power",
        "servo",
        "sharp",
        "ultrasonic",
    }
    assert parameters["power"]["enabled"] is True
    assert all(
        not config["enabled"]
        for name, config in parameters.items()
        if name != "power"
    )


def test_public_launch_starts_only_the_accessory_container():
    launch_text = (PACKAGE_ROOT / "launch" / "accessories.launch.py").read_text()

    assert 'executable="accessory_container"' in launch_text
    for removed_interface in ("cmd_vel", "gamepad", "mapping", "mecanum"):
        assert removed_interface not in launch_text


def test_imu_component_publishes_sensor_frame_acceleration():
    source = (PACKAGE_ROOT / "src" / "components" / "imu_component.cpp").read_text()
    for axis in "XYZ":
        assert f"GetRawAccel{axis}()" in source
        assert f"GetWorldLinearAccel{axis}()" not in source
