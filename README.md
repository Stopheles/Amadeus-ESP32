<h1 align="center">Amadeus ESP32</h1>
<p align="center"><strong>A little piece of <em>Steins;Gate 0</em> for your desk.</strong></p>
<p align="center">
  <a href="https://github.com/Stopheles/Amadeus-ESP32/releases/tag/v3.0.5">Download v3.0.5</a> ·
  <a href="docs/setup.md">Set up your board</a> ·
  <a href="docs/build.md">Build from source</a> ·
  <a href="README.zh-CN.md">简体中文</a>
</p>

In *Steins;Gate 0*, a call to Amadeus starts with a familiar face on a small screen. I wanted to recreate a quieter moment from that idea. You finish a conversation, switch the device off, and come back the next day. **What will Kurisu remember?**

This fan project turns a 4.3-inch Waveshare touchscreen into a portrait voice companion inspired by Kurisu Makise. The ESP32-S3 draws her expressions, plays her voice and keeps a journal on a microSD card. Once configured, it runs on USB power and Wi-Fi with no PC or personal server.

<p align="center">
  <img src="docs/expressions.png" width="768" alt="Eight portrait previews. Kurisu looks ahead, rests her chin on her hand, looks surprised, smiles, blushes, frowns, looks sad and turns serious.">
  <br>
  <sub>Eight states from the firmware artwork at 480 × 800 per portrait. The numbered labels appear only in this preview.</sub>
</p>

## The first minute

Tap the portrait to reveal the controls, then tap **说话** (Talk). Try asking something a little unfair.

> If I sent yesterday’s version of myself a warning, which of us would remember sending it?

The character prompt favors a short answer, a concrete example and the occasional dry objection. Try disagreeing. You can interrupt a reply with **打断** (Interrupt), or let the device listen for a follow-up. After a few seconds of silence it goes back to idle. The controls disappear, Kurisu blinks, and every so often she glances away.

For a better test of Amadeus, tell her **“I named the mint plant on my windowsill Unit Two.”** Check that the note appears in **设置 → 更多 → 记忆管理** (Settings → More → Memory). Restart, reconnect and ask **“What did I name my mint plant?”** This tests whether a detail survived beyond the current conversation. You can inspect, correct or delete the note if she gets it wrong.

## What lives on the board?

| On the ESP32-S3 | In the cloud |
| --- | --- |
| Touch input, recording and audio playback | Qwen3 ASR Flash transcribes the recording |
| Local search over the microSD journal | DeepSeek Flash generates the reply using selected context |
| Sentence timing, bilingual captions and mouth movement | Qwen3 TTS Flash synthesizes each spoken sentence |

**Voice and language.** Ask in English or Japanese to hear a reply in that language with Simplified Chinese subtitles. For Mandarin questions, choose Mandarin or Japanese speech. The menus are in Simplified Chinese. Five synthetic voices are available, including the default, Ono Anna.

**Animation.** A native-resolution portrait stays on screen while small eye and mouth regions change independently. Speech amplitude drives three mouth openings. The full expression layer handles larger gestures, such as resting a hand under the chin. This lets the little board spend less time redrawing hair and clothing during speech.

**Memory.** The fictional Amadeus preserves a person's memories. This implementation keeps a searchable collection of notes from your own conversations. It can miss a connection, mishear a name or recall an outdated preference. You can review what it saved.

> [!IMPORTANT]
> Voice conversations require internet access and your own API accounts. Audio goes to Alibaba Cloud. DeepSeek receives the transcript, recent conversation and selected notes. The card stores readable text, and saved API keys are readable from device storage. [Read the privacy and deletion notes](docs/setup.md#privacy-and-deletion) before sharing a device.

## Make one

The tested board is the **Waveshare ESP32-S3-Touch-LCD-4.3C-BOX** with 16 MB of flash. Bring a USB data cable, a microSD card, 2.4 GHz Wi-Fi and access to DeepSeek and Alibaba Cloud Model Studio (DashScope). A 64 GB card was used during development.

| I want to… | Start here |
| --- | --- |
| Install the prebuilt firmware | [Download, verify and flash](docs/setup.md#install-the-firmware) |
| Connect a hotspot or change the voice | [First conversation and controls](docs/setup.md#first-conversation) |
| Fix a missing portrait or a silent reply | [Troubleshooting](docs/setup.md#troubleshooting) |
| Change the character, memory or artwork | [Source map and build guide](docs/build.md) |

The v3.0.5 application has run on the target board. A complete installation on a blank board still needs verification. Check the exact board and back up your flash before writing.

## Credits

Built on [xiaozhi-esp32 v2.6.1](https://github.com/78/xiaozhi-esp32/tree/275a70764fb24fb7c9bd0e2aee5112d51a313902). This is an unofficial fan project inspired by *Steins;Gate 0*. The [MIT license](LICENSE) covers the code. The characters and artwork belong to their respective rights holders and are outside that license.
