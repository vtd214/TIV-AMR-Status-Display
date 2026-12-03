#!/usr/bin/env python3

import argparse
import math
import time

import serial
import rclpy

from rclpy.node import Node
from rclpy.qos import qos_profile_sensor_data
from nav_msgs.msg import Odometry


class Bridge(Node):

    def __init__(self, port, topic):

        super().__init__(
            "amr_display_bridge"
        )

        self.ser = serial.Serial(

            port,

            115200,

            timeout=0,

            write_timeout=0.2,

            exclusive=True
        )

        self.last = None

        self.speed = 0.0
        self.omega = 0.0

        self.sub = self.create_subscription(

            Odometry,

            topic,

            self.on_odom,

            qos_profile_sensor_data
        )

        self.timer = self.create_timer(

            0.2,

            self.send
        )

    def on_odom(self, msg):

        t = msg.twist.twist

        v = math.hypot(

            t.linear.x,

            t.linear.y
        )

        w = t.angular.z

        if (

            math.isfinite(v) and

            math.isfinite(w) and

            v <= 100 and

            abs(w) <= 100
        ):

            self.speed = v
            self.omega = w

            self.last = time.monotonic()

    def send(self):

        if self.last is None:
            return

        if time.monotonic() - self.last > 0.5:
            return

        # Unknown fields:
        # Battery = -1
        # RPM = 32767
        # Mode = -1
        # Fault = -1

        packet = (

            f"AMR_LIVE,-1,"

            f"{self.speed:.4f},"

            f"32767,32767,32767,32767,"

            f"-1,-1,"

            f"{self.omega:.4f}\n"
        )

        try:

            self.ser.write(
                packet.encode("ascii")
            )

            self.ser.reset_input_buffer()

        except (
            OSError,
            serial.SerialException
        ) as e:

            self.get_logger().error(str(e))

            raise


def main():

    p = argparse.ArgumentParser()

    p.add_argument(
        "--port",
        required=True
    )

    p.add_argument(
        "--odom-topic",
        default="/odom"
    )

    a = p.parse_args()

    rclpy.init()

    node = None

    try:

        node = Bridge(
            a.port,
            a.odom_topic
        )

        rclpy.spin(node)

    except KeyboardInterrupt:

        pass

    finally:

        if node:

            node.ser.close()

            node.destroy_node()

        if rclpy.ok():

            rclpy.shutdown()


if __name__ == "__main__":

    main()
