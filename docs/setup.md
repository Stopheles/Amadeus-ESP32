[Amadeus ESP32](../README.md) / Setup guide

# From a new board to a first conversation

These instructions target the **Waveshare ESP32-S3-Touch-LCD-4.3C-BOX**, 16 MB flash, with the supplied partition table. Similar screen sizes do not guarantee matching audio hardware, pins or flash layouts. If the device already runs v3.0.5, skip to [First conversation](#first-conversation).

## Install the firmware

1. Download **Amadeus-ESP32-v3.0.5.zip** from [Releases](https://github.com/Stopheles/Amadeus-ESP32/releases/tag/v3.0.5). Choose the named asset rather than GitHub's automatic source archive. Extract it and open a terminal in the extracted directory.
2. Compare the six binary files against the included SHA256SUMS.txt. In PowerShell, use `Get-FileHash *.bin -Algorithm SHA256`. On Linux, use `sha256sum -c SHA256SUMS.txt`.
3. Connect the board with a USB data cable. Install the tools and identify the port.

~~~sh
python -m pip install "esptool>=5,<6" pyserial
python -m serial.tools.list_ports
~~~

Replace **COM3** throughout with the port for your board. Disconnect any serial monitor. Back up the card separately, then save the board's flash in a private location. Check that the backup completed before continuing.

~~~sh
python -m esptool --chip esp32s3 -p COM3 read-flash 0x0 0x1000000 private-backup.bin
~~~

> [!WARNING]
> The next command replaces the bootloader, partition table, OTA selection, firmware and assets. The backup may contain credentials. Keep it out of source control. The complete blank-board procedure has not yet been verified end to end.

~~~sh
python -m esptool --chip esp32s3 -p COM3 -b 460800 write-flash 0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin 0x20000 xiaozhi.bin 0x800000 generated_assets.bin 0xB00000 hd_kurisu.bin
~~~

Wait for verification and restart. Power down before inserting the microSD card.

## First conversation

Tap the portrait, then **设置** (Settings). Scan for Wi-Fi, select an encrypted network and enter its password. The device restarts and tests the connection. For an iPhone hotspot, enable Maximize Compatibility if the network is missing.

From the extracted release folder, run the USB console. Its prompts are in Chinese.

~~~sh
python amadeus_usb.py --port COM3
~~~

Enter one command at a time. For the first three commands, press Enter **before** typing the value at the hidden prompt.

| Command | What to enter or expect |
| --- | --- |
| `KEY` | Your DeepSeek API key |
| `VOICE` | Your Alibaba Cloud Model Studio API key for speech recognition and synthesis |
| `SPACE` | Enter `default` for the public Beijing endpoint or your compatible workspace ID |
| `STATUS` | Check the credential and clock status |
| `TEST-TTS` | Test speech playback |
| `PERSIST` | Optional. Type `YES` to store credentials in plaintext across reboots |
| `EXIT` | Close the console. Unsaved credentials stay active until restart |

Try **说话** (Talk) and ask a short question. If you chose to persist keys, power the board from a separate USB supply and check that it reconnects and answers after reboot.

## Controls

| Screen label | Action |
| --- | --- |
| 设置 | Settings. Tap the portrait first if the controls have faded away |
| 说话 / 结束 | Start speaking / submit the recording and end follow-up listening |
| 打断 | Interrupt playback and speak again |
| 语言 / 音色 | Cycle through response languages or voices |
| 更多 | More settings, including volume, brightness, dimming and subtitle size |
| 记忆管理 | Browse, search, correct or remove saved notes |

In continuous mode, the device waits up to five seconds for a follow-up and allows up to ten rounds. Voice interruption is optional and off by default. If room noise causes interruptions, use the touch button instead.

## Privacy and deletion

- The device sends speech to DashScope for recognition and reply text for synthesis. DeepSeek receives the transcript, recent turns and up to ten retrieved notes within a roughly 1,800-byte context budget for notes. API usage may incur charges.
- The microSD card stores notes and, by default, a separate daily text archive. Turning archiving off stops future entries. Editing a note leaves the original archive untouched. Deleted records can remain on the card until overwritten.
- Clearing memory from the settings menu removes the current journal and its text archives. Separate notes, old backups and credentials are outside that operation. The USB command `ERASE` with confirmation removes saved API credentials. Revoke keys at the provider if you no longer control the device.

## Troubleshooting

| Symptom | First check |
| --- | --- |
| Only the portrait is visible | Tap once. Controls hide after about three idle seconds. |
| Menus appear without a portrait | Check the checksum of hd_kurisu.bin and its absolute address, 0xB00000. |
| The console rejects the board | Confirm the port and use the console bundled with the installed firmware version. |
| No spoken reply | Check Wi-Fi, clock synchronization and both API accounts. Try TEST-TTS to isolate speech playback. |
| Keys disappear after restarting | PERSIST requires a separate YES confirmation. |
| A detail went missing | Check the card and the saved note in Memory. A line in the daily archive does not guarantee a searchable note. |
