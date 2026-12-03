#!/usr/bin/env python3

import tkinter as tk
from tkinter import ttk
import serial


class App:

    def __init__(self, root):

        self.root = root
        self.ser = None

        root.title("TIV | AMR Simulator V3.0")
        root.configure(bg="#0B1220")
        root.geometry("540x700")

        self.port = tk.StringVar(
            value="/dev/ttyUSB0"
        )

        self.status = tk.StringVar(
            value="Disconnected"
        )

        self.packet = tk.StringVar()

        self.battery = tk.IntVar(value=85)
        self.speed = tk.DoubleVar(value=0)
        self.omega = tk.DoubleVar(value=0)

        self.rpm = [
            tk.IntVar(value=0)
            for _ in range(4)
        ]

        self.auto = tk.BooleanVar(value=True)
        self.fault = tk.BooleanVar(value=False)
        self.tx = tk.BooleanVar(value=True)

        style = ttk.Style()
        style.theme_use("clam")

        style.configure(
            "TFrame",
            background="#0B1220"
        )

        style.configure(
            "TLabel",
            background="#0B1220",
            foreground="#E2E8F0"
        )

        style.configure(
            "TCheckbutton",
            background="#0B1220",
            foreground="#E2E8F0"
        )

        f = ttk.Frame(root, padding=14)
        f.pack(fill="both", expand=True)

        ttk.Label(
            f,
            text="TIV / AMR TELEMETRY SIMULATION",
            font=("DejaVu Sans", 15, "bold")
        ).pack()

        ttk.Entry(
            f,
            textvariable=self.port
        ).pack(fill="x", pady=4)

        self.buttons(
            f,
            [
                ("CONNECT", self.connect),
                ("DISCONNECT", self.disconnect)
            ]
        )

        ttk.Label(
            f,
            textvariable=self.status
        ).pack()

        sliders = [

            (
                "Battery (%)",
                self.battery, 0, 100, 1
            ),

            (
                "Linear speed (m/s)",
                self.speed, 0, 1, 0.01
            ),

            (
                "Angular Z (rad/s)",
                self.omega, -2, 2, 0.05
            )
        ]

        sliders += [

            (
                f"Motor {i+1} RPM",
                v, -300, 300, 1
            )

            for i, v in enumerate(self.rpm)
        ]

        for label, var, lo, hi, res in sliders:

            tk.Scale(
                f,
                label=label,
                variable=var,
                from_=lo,
                to=hi,
                resolution=res,
                orient="horizontal",
                bg="#0B1220",
                fg="#E2E8F0",
                troughcolor="#26394D",
                highlightthickness=0
            ).pack(fill="x")

        row = ttk.Frame(f)
        row.pack(fill="x")

        for label, var in [

            ("AUTO", self.auto),
            ("FAULT", self.fault),
            ("HEARTBEAT", self.tx)

        ]:

            ttk.Checkbutton(
                row,
                text=label,
                variable=var
            ).pack(side="left")

        self.buttons(

            f,

            [

                (
                    "RUN",
                    lambda: self.motion(
                        0.45,
                        0,
                        [125] * 4
                    )
                ),

                (
                    "ROTATE",
                    lambda: self.motion(
                        0,
                        0.6,
                        [125, -125, 125, -125]
                    )
                ),

                (
                    "STOP",
                    lambda: self.motion(
                        0,
                        0,
                        [0] * 4
                    )
                )
            ]
        )

        ttk.Label(
            f,
            textvariable=self.packet,
            wraplength=500
        ).pack(pady=6)

        root.protocol(
            "WM_DELETE_WINDOW",
            self.close
        )

        self.tick()

    def buttons(self, f, items):

        r = ttk.Frame(f)

        r.pack(fill="x", pady=3)

        for text, fn in items:

            ttk.Button(
                r,
                text=text,
                command=fn
            ).pack(
                side="left",
                fill="x",
                expand=True
            )

    def motion(self, s, w, r):

        self.speed.set(s)
        self.omega.set(w)

        for var, val in zip(self.rpm, r):

            var.set(val)

    def connect(self):

        if self.ser:
            return

        try:

            self.ser = serial.Serial(

                self.port.get(),

                115200,

                timeout=0,

                write_timeout=0.2,

                exclusive=True
            )

            self.status.set("Connected")

        except (OSError, serial.SerialException) as e:

            self.status.set(str(e))

    def disconnect(self):

        if self.ser:

            self.ser.close()

            self.ser = None

        self.status.set("Disconnected")

    def tick(self):

        packet = ",".join([

            "AMR",

            str(self.battery.get()),

            f"{self.speed.get():.2f}",

            *[str(v.get()) for v in self.rpm],

            str(int(self.auto.get())),

            str(int(self.fault.get())),

            f"{self.omega.get():.2f}"

        ]) + "\n"

        self.packet.set(packet.strip())

        if self.ser:

            try:

                if self.tx.get():

                    self.ser.write(
                        packet.encode("ascii")
                    )

                    self.ser.reset_input_buffer()

                    self.status.set(
                        "Transmitting / SIMULATION"
                    )

                else:

                    self.status.set(
                        "Heartbeat paused"
                    )

            except (
                OSError,
                serial.SerialException
            ) as e:

                self.disconnect()

                self.status.set(str(e))

        self.root.after(200, self.tick)

    def close(self):

        self.disconnect()

        self.root.destroy()


if __name__ == "__main__":

    root = tk.Tk()

    App(root)

    root.mainloop()
