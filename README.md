<h1 align="center">Amadeus ESP32</h1>
<p align="center">
  <strong>把《命运石之门 0》里的那通电话，带到你的书桌上。</strong><br>
  <em>A call to Amadeus from Steins;Gate 0, right at your desk.</em>
</p>
<p align="center">
  <a href="https://github.com/Stopheles/Amadeus-ESP32/releases/tag/v3.0.5">下载固件 · v3.0.5</a> &nbsp;·&nbsp;
  <a href="README.zh-CN.md">中文指南</a> &nbsp;·&nbsp;
  <a href="docs/setup.md">Setup</a> &nbsp;·&nbsp;
  <a href="docs/build.md">Build from source</a>
</p>

在《命运石之门 0》里，冈部拿起手机，屏幕那头是熟悉的红莉栖。做这台 Amadeus 时，我最想还原的是挂断之后的事。**第二天再见面，她还记得昨天聊到哪儿了吗？**

In *Steins;Gate 0*, Okabe picks up his phone and sees a familiar face. When I started building my own Amadeus, I kept thinking about what happens after the call ends. **If I came back tomorrow, could Kurisu pick up where we left off?**

这是一台以牧濑红莉栖为灵感的桌面语音助手。ESP32-S3 负责在 4.3 英寸竖屏上呈现她的表情，把值得记住的对话细节写进 microSD 卡。配置好 Wi-Fi 和语音、对话服务后，接上 USB 电源就能独立使用。

Amadeus is a fan-built voice companion inspired by Kurisu Makise. An ESP32-S3 brings her expressions to life on a 4.3-inch portrait display and saves notes from your conversations to a microSD card. After setup, all you need on your desk is USB power and Wi-Fi.

<p align="center">
  <img src="docs/expressions.png" width="768" alt="红莉栖的八种表情预览 · Kurisu at rest, thinking, surprised, smiling, blushing, angry, sad and serious">
  <br>
  <sub>固件素材预览，每幅 480 × 800。编号仅用于展示。<br>Eight portraits from the firmware artwork, each 480 × 800. Labels appear only in this preview.</sub>
</p>

## 第一通电话 · The first call

轻触屏幕，点「说话」。如果不知道怎么开场，不妨把这个难题交给她。

The menus are in Simplified Chinese. Tap the portrait, then **说话** (Talk). If you need an opening line, try giving her a paradox.

> 助手，要是我给昨天的自己发了一条警告，结果今天什么都没发生，那我为什么还要发这条消息？
>
> If I warned my past self and nothing happened today, what made me send the warning in the first place?

她会怎么反驳你，交给她自己决定。说到一半想插话，可以点「打断」。安静几秒，按钮就会隐去，偶尔能看见她眨眨眼，把视线移向一旁。

Her reply is generated on the spot. Tap **打断** (Interrupt) if you want to challenge her reasoning. Leave the screen alone for a few seconds and the controls slip away. You might catch her blinking or glancing off to one side.

## 第二天 · The next day

比起时间旅行，一盆薄荷更适合测试记忆。下面两句话分别在重启前后说，中间可以到「设置 → 更多 → 记忆管理」确认那条笔记已经保存。

For a memory test, try something less cosmic. Tell her about a plant, check the saved note under **设置 → 更多 → 记忆管理** (Settings → More → Memory), then restart the board and reconnect.

| | 中文 | English |
| --- | --- | --- |
| 第一次 · First call | 我给窗台上那盆薄荷取了个名字，叫二号机。 | I named the mint plant on my windowsill Unit Two. |
| 重启后 · After restart | 你还记得那盆薄荷叫什么吗？ | Do you remember what I called the mint plant? |

记忆来自你们聊过的内容。她可能听错名字，也可能没找到那条笔记。你可以在屏幕上查看、修改或删除它。

The journal grows out of your conversations. She can mishear a name or miss a relevant note. You can review, correct and delete entries on the touchscreen.

## 屏幕背后 · Behind the screen

| | 中文 | English |
| --- | --- | --- |
| 画面 · Display | 眨眼和口型只刷新局部，音量控制嘴巴张开的幅度。 | The display updates the eyes and mouth independently. Speech volume drives three mouth positions. |
| 声音 · Voice | 内置五种合成音色，默认小野杏。日语或英语提问时，原文与中文字幕逐句显示。 | Choose from five synthetic voices, including the default, Ono Anna. English and Japanese replies pair the spoken line with Simplified Chinese captions. |
| 设备 · Hardware | 使用微雪 ESP32-S3-Touch-LCD-4.3C-BOX，16 MB 闪存。开发时使用了 64 GB 储存卡。 | Tested on the Waveshare ESP32-S3-Touch-LCD-4.3C-BOX with 16 MB flash and a 64 GB microSD card. |
| 联网 · Services | 百炼负责语音识别与合成，DeepSeek 负责对话。需自备密钥，调用可能产生费用。 | Alibaba Cloud DashScope handles speech recognition and synthesis. DeepSeek generates replies. Bring your own API keys. Usage charges may apply. |

> [!IMPORTANT]
> **记忆存在本地，语音对话需要联网。** 百炼会收到录音和待合成的文本，DeepSeek 会收到转写文字、近期对话和选中的记忆。卡上的文字和设备中保存的密钥均为明文。
>
> **The journal is local. Voice conversations require internet access.** DashScope receives recordings for transcription and replies for speech synthesis. DeepSeek receives transcripts, recent conversation and retrieved notes. Stored text and saved credentials are unencrypted. [Privacy and deletion](docs/setup.md#privacy-and-deletion)

## 动手复刻 · Build your own

| | 中文 | English |
| --- | --- | --- |
| 01 | [硬件准备与刷机](README.zh-CN.md#安装) | [Download, back up and flash](docs/setup.md#install-the-firmware) |
| 02 | [首次开机与配网](README.zh-CN.md#第一次开机) | [Connect Wi-Fi and configure API keys](docs/setup.md#first-conversation) |
| 03 | [操作与记忆管理](GUIDE.md) | [Controls](docs/setup.md#controls) · [Troubleshooting](docs/setup.md#troubleshooting) |
| 04 | [修改角色与编译源码](README.zh-CN.md#从哪里开始改) | [Customize the character and build the firmware](docs/build.md) |

v3.0.5 已在目标板运行，尚未在空白开发板上验证完整刷机流程。刷写前请核对型号并备份。

The v3.0.5 application has run on the target hardware. A full installation on a blank board still needs verification. Check the exact model and back up your device first.

## 致谢与许可 · Credits

本项目是受《命运石之门 0》启发的非官方同人作品，基于 [xiaozhi-esp32 v2.6.1](https://github.com/78/xiaozhi-esp32/tree/275a70764fb24fb7c9bd0e2aee5112d51a313902) 开发。代码沿用 [MIT 许可](LICENSE)，角色与美术素材的权利归各自权利人所有。

An unofficial *Steins;Gate 0* fan project built on xiaozhi-esp32. The MIT license covers the code. Characters and artwork remain the property of their respective rights holders.
