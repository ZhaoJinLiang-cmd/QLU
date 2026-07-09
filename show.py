#!/usr/bin/env python3
"""
智能猫窝上位机（最终版）
- 接收 STM32 数据格式：@T:xx.x,H:xx.x,L:xxx,W:xx.x,NH3:xx.x\r\n
- 温度 >30℃ 开风扇(F)，<28℃ 关风扇(f)
- 光照 <100 开灯(L)，>200 关灯(l)
- 氨气 >5 报警(N)，≤5 解除(n)
- 多个指令合并为一个数据包下发
- Rich 动态仪表盘显示
"""

import serial
import sys
import time
import re
import threading
from datetime import datetime
from rich.live import Live
from rich.panel import Panel
from rich.table import Table
from rich.layout import Layout
from rich.text import Text
from rich.console import Console

# ================= 配置参数 =================
SERIAL_PORT = "/dev/ttyS9"   # 你的实际串口设备
BAUD_RATE = 115200

# 控制阈值
TEMP_OPEN = 30.0
TEMP_CLOSE = 28.0
LIGHT_OPEN = 100
LIGHT_CLOSE = 200
NH3_THRESHOLD = 5.0          # 氨气报警阈值
# ===========================================

class Controller:
    def __init__(self, port, baud):
        try:
            self.ser = serial.Serial(port, baud, timeout=1)
        except Exception as e:
            print(f"无法打开串口 {port}: {e}")
            sys.exit(1)

        # 传感器最新值
        self.temp = 0.0
        self.humi = 0.0
        self.light = 0
        self.weight = 0.0
        self.nh3 = 0.0

        # 外设状态（0=关闭，1=开启）
        self.fan_state = 0
        self.light_state = 0
        self.nh3_alert_state = 0

        self.lock = threading.Lock()

    def send_command(self, cmd_str: str):
        """发送指令，格式 @cmd_str\r\n"""
        frame = f"@{cmd_str}\r\n".encode()
        with self.lock:
            self.ser.write(frame)
        print(f">> 已发送指令: {cmd_str}")

    def apply_control(self):
        """根据传感器值判断并下发指令（合并发送）"""
        commands = []

        # 风扇
        if self.temp > TEMP_OPEN and self.fan_state == 0:
            commands.append("F")
            self.fan_state = 1
        elif self.temp < TEMP_CLOSE and self.fan_state == 1:
            commands.append("f")
            self.fan_state = 0

        # 灯光
        if self.light < LIGHT_OPEN and self.light_state == 0:
            commands.append("L")
            self.light_state = 1
        elif self.light > LIGHT_CLOSE and self.light_state == 1:
            commands.append("l")
            self.light_state = 0

        # 氨气报警
        if self.nh3 > NH3_THRESHOLD and self.nh3_alert_state == 0:
            commands.append("N")
            self.nh3_alert_state = 1
        elif self.nh3 <= NH3_THRESHOLD and self.nh3_alert_state == 1:
            commands.append("n")
            self.nh3_alert_state = 0

        if commands:
            self.send_command("".join(commands))

    def close(self):
        self.ser.close()


def parse_line(line: str):
    """解析一行数据，返回传感器字典，失败返回 None"""
    # 先匹配基本四字段
    match = re.search(r"T:([\d.]+),H:([\d.]+),L:(\d+),W:([\d.]+)", line)
    if not match:
        return None
    data = {
        "temp": float(match.group(1)),
        "humi": float(match.group(2)),
        "light": int(match.group(3)),
        "weight": float(match.group(4)),
        "nh3": 0.0,
    }
    # 匹配氨气字段 NH3: 后跟数字
    nh3_match = re.search(r"NH3:([\d.]+)", line)
    if nh3_match:
        data["nh3"] = float(nh3_match.group(1))
    return data


def build_dashboard(ctrl: Controller):
    """生成 Rich 动态仪表盘"""
    now = datetime.now().strftime("%Y-%m-%d  %H:%M:%S")
    title = Text("🐱 智能猫窝 · 环境监控", style="bold white on blue")
    subtitle = Text(now, style="dim")

    # 传感器数值表
    sensors_table = Table.grid(padding=(0, 4))
    sensors_table.add_column(style="bold cyan", width=14)
    sensors_table.add_column(style="white", justify="right")
    sensors_table.add_row("🌡 温度 (°C)", f"{ctrl.temp:.1f}")
    sensors_table.add_row("💧 湿度 (%)", f"{ctrl.humi:.1f}")
    sensors_table.add_row("☀️ 光照 (lux)", f"{ctrl.light}")
    sensors_table.add_row("⚖️ 体重 (kg)", f"{ctrl.weight:.2f}")
    sensors_table.add_row("☣️ 氨气 (ppm)", f"{ctrl.nh3:.1f}")

    # 外设状态
    fan_on = ctrl.fan_state == 1
    light_on = ctrl.light_state == 1
    nh3_alert = ctrl.nh3_alert_state == 1

    fan_text = Text("🌀 风扇 : ", style="bold") + Text(
        "开启" if fan_on else "关闭", style="bold green" if fan_on else "red"
    )
    light_text = Text("💡 灯光 : ", style="bold") + Text(
        "开启" if light_on else "关闭", style="bold green" if light_on else "red"
    )
    nh3_text = Text("☣️ 氨气报警 : ", style="bold") + Text(
        "⚠️ 超标" if nh3_alert else "正常", style="bold yellow" if nh3_alert else "white"
    )
    hint = Text("指令: F/f(风扇)  L/l(灯光)  N/n(氨气)", style="dim")

    layout = Layout()
    layout.split(
        Layout(Text.assemble(title, "\n", subtitle), size=3),
        Layout(sensors_table, size=10),
        Layout(Text.assemble(fan_text, "\n", light_text, "\n", nh3_text, "\n", hint), size=5),
    )
    return Panel(layout, border_style="bright_blue", padding=(1, 2))


def main():
    console = Console()
    ctrl = Controller(SERIAL_PORT, BAUD_RATE)
    console.print(f"正在监听串口 {SERIAL_PORT}...\n")

    try:
        with Live(build_dashboard(ctrl), refresh_per_second=4, screen=True) as live:
            while True:
                line = ctrl.ser.readline().decode("utf-8", errors="ignore").strip()
                if line:
                    parsed = parse_line(line)
                    if parsed:
                        ctrl.temp = parsed["temp"]
                        ctrl.humi = parsed["humi"]
                        ctrl.light = parsed["light"]
                        ctrl.weight = parsed["weight"]
                        ctrl.nh3 = parsed["nh3"]
                        ctrl.apply_control()
                        live.update(build_dashboard(ctrl))
    except KeyboardInterrupt:
        console.print("\n[bold yellow]程序已退出[/bold yellow]")
    finally:
        ctrl.close()


if __name__ == "__main__":
    main()