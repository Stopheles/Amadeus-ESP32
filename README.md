# Amadeus ESP32 · v3.0.5

微雪 ESP32-S3-Touch-LCD-4.3C-BOX 的竖屏语音助手。480×800 高清近景、眨眼与待机视线、语音口型、逐句双语字幕、触摸选网和 TF 卡记忆。

对话使用 DeepSeek，语音使用阿里云百炼。日常运行需要联网和独立供电，无需电脑。详见[操作与记忆管理](GUIDE.md)。

## 安装

从 [Releases](../../releases) 下载压缩包，解压后按 SHA256SUMS.txt 核对文件。仅适用于 16 MB Flash 及所附分区表。先备份原机 Flash 和 TF 卡。以下整套写入会覆盖引导程序、分区表、OTA 状态、应用和资源，已有正常运行的 v3.0.5 无需重刷。请把 COM3 换成实际串口。

~~~sh
python -m pip install esptool pyserial
python -m esptool --chip esp32s3 -p COM3 -b 460800 write-flash 0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin 0x20000 xiaozhi.bin 0x800000 generated_assets.bin 0xB00000 hd_kurisu.bin
python amadeus_usb.py --port COM3
~~~

在串口工具逐个输入 KEY、VOICE 和 SPACE，按隐藏输入提示配置。北京公共接口的 SPACE 使用 default。PERSIST 将密钥明文写入设备。Wi-Fi 可从屏幕配置。请限制 API 额度，勿分享带凭据的设备备份。TF 卡上的记忆和聊天存档为明文，相关记忆会作为对话上下文发送给模型。安装包不含个人配置或记忆。

## 源码构建

基于 [xiaozhi-esp32 v2.6.1](https://github.com/78/xiaozhi-esp32/tree/275a70764fb24fb7c9bd0e2aee5112d51a313902)。所有定制源文件位于 overlay。使用 Python 3.12、Git 和 ESP-IDF 6.1.1，在已激活 IDF 的终端执行以下命令。

~~~sh
python prepare.py
cd firmware
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;board.defaults" set-target esp32s3
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;board.defaults" build
~~~

prepare.py 校验上游提交并覆盖定制文件。主要入口为 main/direct.cc，本地记忆见 main/ama_journal.h。高清包独立存放在 assets 分区偏移 0x300000，标准构建不会生成它。先确认生成的 generated_assets.bin 不超过 3145728 字节，高清包不超过 5242880 字节。使用发布包的高清文件，或安装 Pillow、numpy、FFmpeg 后将 KURISU_SOURCE 指向含 video 子目录的原素材目录并运行 build_hd_kurisu.py。原始视频不随仓库分发。

## 验证范围

v3.0.5 应用已在目标板启动，实测待机 18 秒内动画定时回调 574 次，已观察到视线计数变化。该数据不代表整屏帧率。整套安装包尚未在空白板上全量刷写验证。

保留上游 MIT 许可。角色和美术资源权利归各自权利人，未包含在代码许可内。公开代码不代表获得角色或美术资源的再分发授权。
