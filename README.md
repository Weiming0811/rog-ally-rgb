# ROG Ally RGB 控制器

适用于原版 **ROG Ally RC71L**（USB VID/PID 0b05:1abe）；提供 Ubuntu 20.04 与 22.04 amd64 安装包，使用 Qt 5。
目前息屏联动针对 X11 的实际 DPMS 状态。未验证 Wayland、Ally X 或其他机型。软件不会调整系统息屏时间、控制器按键映射或写入固件更新。

## Ubuntu 20.04 安装

    sudo apt install ./rog-ally-rgb_1.1.1+focal1_amd64.deb

已在原版 ROG Ally 的 Ubuntu 20.04 上验证安装、卸载、重装，且重装后可从应用菜单启动。20.04 使用 Python 3.8 自带模块，不用执行 --setup。安装后在「显示应用程序」中搜索 RGB，图标为深色底、蓝粉双灯环。20.04 使用设备原始 RGB 接口，不需要内核模块移植；需让桌面用户属于 plugdev。

## Ubuntu 22.04 安装

从 GitHub Releases 下载 deb 和 SHA256SUMS。在下载目录执行：

    sha256sum -c SHA256SUMS
    sudo apt install ./rog-ally-rgb_1.1.1_amd64.deb
    /usr/bin/rog-ally-rgb --setup

安装后可直接从「显示应用程序」打开 ROG Ally RGB 控制器，图标是深色底、蓝粉双灯环。不需要手动创建快捷方式。

最后一条用桌面用户运行，不要加 sudo。它在用户的专用 Python 环境安装固定版本 HHD 2.6.0，不会开启 Handheld Daemon 服务。不改用系统 pip，也不在 apt 安装期间联网装 Python 包。若 evdev 需要编译，补装 python3-dev 与 gcc。

原版设备需由内核提供 /sys/class/leds/asus::kbd_backlight。确认本机桌面用户属于 plugdev；如不属于，可执行 sudo usermod -aG plugdev "$USER"。安装规则和权限首次生效需要重新登录或重启；如需重新加载规则，可执行 sudo udevadm control --reload-rules。不要以 root 启动 GUI。

如果此前手工装过同名软件，用户目录的旧菜单与自启动入口可能覆盖新包。可先备份并停用旧条目，或直接用 /usr/bin/rog-ally-rgb-gui 打开新界面；不要同时运行两个控制摇杆灯的程序。

## 使用

- 支持静态、呼吸、颜色循环、彩虹旋转、手动关闭；保留调色、亮度与左右侧控制。
- 默认勾选「摇杆灯跟随屏幕亮灭」。首次请在「两侧」应用一次灯效，保存完整配置后，下次息屏自动熄灯，唤屏恢复设置。手动关灯后，唤屏不会自动亮灯。
- 息屏联动由桌面登录时启动的后台进程处理，关闭 GUI 不影响联动。取消勾选即可停用联动。
- 卸载：sudo apt remove rog-ally-rgb。用户配置与专用 Python 环境默认保留。

## 从源码构建

    sudo apt install build-essential cmake qtbase5-dev dpkg-dev
    ./packaging/build-deb.sh jammy   # Ubuntu 22.04
    ./packaging/build-deb.sh focal   # 在 Ubuntu 20.04 构建

安装包和校验值写入 dist/。本仓库只包含控制器源码与构建文件，不附带本机灯效配置或第三方依赖源码。22.04 RGB 后端调用 [Handheld Daemon 2.6.0](https://pypi.org/project/hhd/2.6.0/) 的 HID 库。
