"""USB test client for the Amadeus development firmware. No automatic API calls."""
import argparse
import getpass
import json
import re
import sys
import time
import serial

def request(port, command, timeout=35):
    data = command.encode("utf-8")
    if len(data) > 1024 or any(ch in data for ch in (0, 10, 13)):
        raise ValueError("Use one line of up to 1024 bytes")
    for i in range(0, len(data), 48):
        port.write(data[i:i+48])
        time.sleep(.03)
    port.write(b"\n")
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        line = port.readline()
        if line.startswith(b"AMA>"):
            return json.loads(line[4:])
    raise TimeoutError("Device did not reply. Check the firmware and USB port.")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="COM3")
    args = parser.parse_args()
    with serial.Serial(args.port,115200,timeout=1,write_timeout=3) as port:
        port.reset_input_buffer()
        if request(port,"PING",8) != "Amadeus Duo v3.0.5":
            sys.exit("请检查固件版本及端口")
        print("KEY 设置 DeepSeek，VOICE 设置百炼，SPACE 输入 default 使用北京公共接口，或设置业务空间 ID")
        print("TONE [Cherry|Maia|Serena|Vivian|Ono Anna] 切换音色，单独输入 TONE 查询")
        print("LANG [auto|zh|ja]，ASK 问题，NOTE save 1 内容，NOTE read 1，NOTE forget 1")
        print("PERSIST 明文保存到设备，ERASE 删除已存密钥，CLEAR 清除当前会话，EXIT 退出")
        print("默认仅本次开机有效。EXIT 不会清空设备。")
        while True:
            line = input("> ").strip()
            if line == "EXIT":
                return
            if line=="WIFI":
                name=input("SSID: ")
                password=getpass.getpass("Wi-Fi password: ")
                print(request(port,"WIFI "+name+"\t"+password))
                del password
            elif line in ("KEY","VOICE","SPACE"):
                key = getpass.getpass(line+" (输入隐藏): ")
                if not re.fullmatch(r"[A-Za-z0-9_.-]{1,200}", key):
                    print("请检查格式")
                    continue
                print(request(port,line+" "+key))
                del key
            elif line in ("PERSIST","ERASE"):
                prompt = ("将明文密钥写入 Flash，持有设备者可能读取并使用额度。建议单独限额。"
                          if line=="PERSIST" else "删除设备保存的密钥配置。")
                if input(prompt+"输入 YES 继续：")=="YES":
                    print(request(port,line))
            elif line.startswith(("ASK ","NOTE ","LANG ","TONE ")) or line in ("LANG","TONE","CLEAR","STATUS","TEST-TTS"):
                print(request(port,line))
            else:
                print("未识别命令。密钥请先输入 KEY 或 VOICE 再按回车。")
if __name__ == "__main__":
    main()
