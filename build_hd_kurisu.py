# -*- coding: utf-8 -*-
"""Build full-height 480x800 native 1:1 RGB565 Ultra-HD Kurisu pack (flush to bottom y=800, zero bottom cutoff!)."""
import pathlib
import struct
import subprocess
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

import os
FFMPEG = os.environ.get("FFMPEG","ffmpeg")
BASE = pathlib.Path(os.environ["KURISU_SOURCE"])
VROOT = BASE / "video"
WORK = pathlib.Path("local-assets")
CACHE = WORK / "hd_preview" / "frames"
CACHE.mkdir(parents=True, exist_ok=True)

# Deep midnight background (less washed-out royal blue on IPS backlight)
BG_RGB = (0x0B, 0x12, 0x20)

# 3:5 aspect crop on 1024x1028 unified stage -> 480x800 full-bleed to bottom y=800!
# At CROP_W=285, CROP_H=475, CROP_Y0=12 -> y=12..487 (crown of hair down through collar, red tie & thinking hand flush to y=800!)
CROP_W, CROP_H = 285, 475
CROP_X0 = (1024 - CROP_W) // 2  # 369..654
CROP_Y0 = 12                     # 12..487

EMO_X0, EMO_W = 20, 440          # x=20..460
EMO_H_FACE = 582                 # For standing emotions: y=0..582 seamlessly blends into base_frame's coat/hair at y=532..580!
EMO_H_FULL = 800                 # For raised-arm emotions (thinking/serious): full y=0..800 flush to bottom edge!

EYE_BOX = (44, 304, 436, 456)    # w=392, h=152
LIP_BOX = (148, 504, 332, 608)   # w=184, h=104


def extract_stage_rgba(clip: str, idx: int) -> Image.Image:
    c_png = CACHE / f"{clip}_{idx:04d}_c.png"
    a_png = CACHE / f"{clip}_{idx:04d}_a.png"
    if not c_png.exists() or not a_png.exists():
        for ch, out_p in [("color", c_png), ("alpha", a_png)]:
            ivf = VROOT / clip / f"{ch}.ivf"
            subprocess.run(
                [FFMPEG, "-y", "-i", str(ivf), "-vf", f"select=eq(n\\,{idx})", "-frames:v", "1", str(out_p)],
                capture_output=True,
                check=True,
            )
    col = Image.open(c_png).convert("RGB")
    alp = Image.open(a_png).convert("L")
    col.putalpha(alp)
    stage = Image.new("RGBA", (1024, 1028), (0, 0, 0, 0))
    ox = (1024 - col.width) // 2
    oy = (1028 - col.height) // 2
    stage.paste(col, (ox, oy), col)
    return stage


def apply_ips_tone(rgba: Image.Image) -> Image.Image:
    """Gentle highlight recovery (gamma 1.09) so nose bridge, jawline & blush aren't blown out by IPS backlight."""
    arr = np.array(rgba, dtype=np.float32)
    rgb = np.clip(arr[:, :, :3] / 255.0, 0.0, 1.0)
    rgb = np.power(rgb, 1.09) * 255.0
    arr[:, :, :3] = rgb
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGBA")


def render_480x800_full(clip: str, idx: int) -> Image.Image:
    """Render full 480x800 frame extending 100% flush to bottom edge y=799 (ZERO bottom fade-out!)."""
    st = extract_stage_rgba(clip, idx)
    cropped = st.crop((CROP_X0, CROP_Y0, CROP_X0 + CROP_W, CROP_Y0 + CROP_H))
    hd = apply_ips_tone(cropped.resize((480, 800), Image.Resampling.LANCZOS))
    bg = Image.new("RGB", (480, 800), BG_RGB)
    bg.paste(hd, (0, 0), hd)
    # Only blend outer 20px left/right margins (x<20, x>=460) cleanly into BG_RGB so 440px-wide overlays have 0 side seam.
    # NEVER fade the bottom! Character coat, tie & hair extend 100% to y=799!
    arr = np.array(bg, dtype=np.float32)
    bg_vec = np.array(BG_RGB, dtype=np.float32)
    for dx in range(30):
        tx = min(1.0, max(0.0, (29 - dx) / 10.0))  # 1.0 for x<=19 and x>=460
        tx = tx * tx * (3.0 - 2.0 * tx)
        if tx > 0:
            arr[:, dx] = arr[:, dx] * (1.0 - tx) + bg_vec * tx
            arr[:, 479 - dx] = arr[:, 479 - dx] * (1.0 - tx) + bg_vec * tx
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGB")


def make_emotion_layer(base_im: Image.Image, emo_full: Image.Image, full_height: bool) -> Image.Image:
    if full_height:
        return emo_full.crop((EMO_X0, 0, EMO_X0 + EMO_W, EMO_H_FULL))
    # Standing emotion: feather y=536..590 directly into base_im's coat & hair (NOT into empty blue!),
    # so base_im's white lab coat, red tie & long hair continue seamlessly from y=592 all the way to y=800!
    b_arr = np.array(base_im.crop((EMO_X0, 0, EMO_X0 + EMO_W, EMO_H_FACE)), dtype=np.float32)
    e_arr = np.array(emo_full.crop((EMO_X0, 0, EMO_X0 + EMO_W, EMO_H_FACE)), dtype=np.float32)
    for y in range(532, EMO_H_FACE):
        t = min(1.0, (y - 532) / 48.0)  # reaches 1.0 at y=580 < 582!
        t = t * t * (3.0 - 2.0 * t)
        e_arr[y] = e_arr[y] * (1.0 - t) + b_arr[y] * t
    return Image.fromarray(np.clip(e_arr, 0, 255).astype(np.uint8), "RGB")


def feathered_patch(base_im: Image.Image, target_im: Image.Image, box: tuple[int, int, int, int], pad: int = 18) -> Image.Image:
    x0, y0, x1, y1 = box
    w, h = x1 - x0, y1 - y0
    b_crop = base_im.crop(box)
    t_crop = target_im.crop(box)
    mask = Image.new("L", (w, h), 0)
    draw = ImageDraw.Draw(mask)
    draw.rounded_rectangle((pad, pad, w - 1 - pad, h - 1 - pad), radius=min(w, h) // 3, fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(radius=pad * 0.55))
    return Image.composite(t_crop, b_crop, mask)


def to_rgb565(im: Image.Image) -> bytes:
    arr = np.array(im, dtype=np.int32)
    bayer = np.array([[0, 2], [3, 1]], dtype=np.int32)
    bh = np.tile(bayer, (arr.shape[0] // 2 + 1, arr.shape[1] // 2 + 1))[: arr.shape[0], : arr.shape[1]]
    r = np.clip(arr[:, :, 0] + (bh * 2 - 3), 0, 255).astype(np.uint16) >> 3
    g = np.clip(arr[:, :, 1] + (bh - 1), 0, 255).astype(np.uint16) >> 2
    b = np.clip(arr[:, :, 2] + (bh * 2 - 3), 0, 255).astype(np.uint16) >> 3
    rgb565 = (r << 11) | (g << 5) | b
    return rgb565.astype("<u2").tobytes()


def main():
    base_frame = render_480x800_full("idle2", 26)
    blink_frames = [render_480x800_full("idle2", idx) for idx in (21, 16, 22)]
    eye_patches = [feathered_patch(base_frame, bf, EYE_BOX, pad=20) for bf in blink_frames]

    mouth_full = [render_480x800_full("speaking_short", idx) for idx in (41, 93, 88)]
    lip_patches = [feathered_patch(base_frame, mf, LIP_BOX, pad=16) for mf in mouth_full]

    # (clip, frame_idx, needs_full_800_height)
    emotion_specs = [
        ("thinking_trans", 119, True),       # 1: thinking (hand on chin -> full 800px height!)
        ("surprise_trans", 59, False),       # 2: surprised (seamless torso blend to y=800!)
        ("smile", 60, False),                # 3: happy smile (seamless torso blend to y=800!)
        ("shy_trans", 59, False),            # 4: bashful blush (seamless torso blend to y=800!)
        ("angry_trans", 59, False),          # 5: tsundere angry (seamless torso blend to y=800!)
        ("sad", 60, False),                  # 6: sad (seamless torso blend to y=800!)
        ("serious_to_thinking", 60, True),   # 7: serious/unimpressed (raised arm -> full 800px height!)
    ]
    emo_layers = [make_emotion_layer(base_frame, render_480x800_full(c, i), fh) for c, i, fh in emotion_specs]

    blobs = [to_rgb565(base_frame)]
    blobs.extend(to_rgb565(ep) for ep in eye_patches)
    blobs.extend(to_rgb565(lp) for lp in lip_patches)
    blobs.extend(to_rgb565(el) for el in emo_layers)
    assert len(blobs) == 14

    geom = struct.pack(
        "<4sHH11H",
        b"AMHD", 2, 14,
        EMO_X0, EMO_W, EMO_H_FULL,
        EYE_BOX[0], EYE_BOX[1], EYE_BOX[2] - EYE_BOX[0], EYE_BOX[3] - EYE_BOX[1],
        LIP_BOX[0], LIP_BOX[1], LIP_BOX[2] - LIP_BOX[0], LIP_BOX[3] - LIP_BOX[1],
    )
    entries = []
    cur_off = 256
    all_imgs = [base_frame] + eye_patches + lip_patches + emo_layers
    for blob, im in zip(blobs, all_imgs):
        entries.append(struct.pack("<IIHH", cur_off, len(blob), im.width, im.height))
        cur_off += len(blob)

    hdr = (geom + b"".join(entries)).ljust(256, b"\x00")
    pack_bytes = hdr + b"".join(blobs)
    out_bin = WORK / "hd_kurisu.bin"
    out_bin.write_bytes(pack_bytes)
    print(f"Wrote {out_bin}: {len(pack_bytes)} bytes ({len(pack_bytes)/1024/1024:.3f} MB <= 5.000 MB)")
    assert len(pack_bytes) <= 5 * 1024 * 1024, "Exceeds 5MB free assets partition space!"

    # Render ALL 8 states (Base + 7 Emotions) composited on 480x800 to inspect bottom edge & seams!
    gallery = [("0: Base 480x800 Full", base_frame)]
    for idx_e, el in enumerate(emo_layers, 1):
        comp = base_frame.copy()
        comp.paste(el, (EMO_X0, 0))
        gallery.append((f"{idx_e}: Emotion #{idx_e} ({el.width}x{el.height})", comp))

    preview = Image.new("RGB", (4 * 480, 2 * 800), (0, 0, 0))
    pdraw = ImageDraw.Draw(preview)
    for gi, (title, gim) in enumerate(gallery):
        gx, gy = (gi % 4) * 480, (gi // 4) * 800
        preview.paste(gim, (gx, gy))
        pdraw.rectangle((gx + 8, gy + 8, gx + 280, gy + 36), fill=(9, 19, 38))
        pdraw.text((gx + 16, gy + 14), title, fill=(140, 226, 235))
    prev_path = WORK / "hd_preview" / "full_bleed_8poses.png"
    preview.save(prev_path)
    print("Saved 8-pose full-bleed preview:", prev_path)


if __name__ == "__main__":
    main()
