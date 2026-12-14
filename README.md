# 星锤坦克 · Orbit Guard

[English guide](README.en.md)

<img align="right" src="assets/orbit-guard.gif" width="240" alt="电脑模拟画面。金色坦克穿过砖墙，拾取星锤，在旋转中扫开一条路。">

开着金色坦克，在砖墙迷宫里保护底部的鹰徽。七道弧形弹幕会自动向前发射，打碎红砖。拾到青色锤子后，一颗带链条的银色星锤会绕车飞旋，扫开钢墙、击退敌车，还能挡掉碰到的红色光弹。

游戏离线运行，无需配网。三关各有 20 辆敌车。红心用完或鹰徽被击中就会结束本局。星锤也会打碎鹰徽周围的护墙，看到「基地告急」时留意底部。

## 怎样开始

1. 标题页按上键切换操作方式，短按下键开关声音，按确定开战。有可用传感器时默认选体感模式。
2. 体感模式下把屏幕朝上，接近平放，稳住片刻完成校准。想往哪边走就轻轻压低哪一边，回到起始角度即可停车。停车时可用上、下键原地左转或右转。
3. 按键模式下战车自动前进。上键左转，下键右转，短按确定停车或继续前进。停下后仍能转向并保持连发。
4. 体感模式按确定暂停，按键模式长按确定暂停。暂停页可切换操作或声音，按确定继续，长按确定回首页。过关或结算后按确定进入下一关或再玩一局。

<br clear="right">

## 游戏设置

在标题、暂停、过关或结算页**长按下键约半秒**打开设置。短按确定切换项目，按上键增加、下键减少。**长按确定**保存并返回，重启后沿用已保存的设置。

- 屏幕亮度可调至 10%–100%，默认 80%，调整时即时预览。
- 游戏音量可调至 0%–100%，默认 70%，调整时会试听。选 0% 静音。
- 无操作 15 秒、30 秒、1 分钟、2 分钟或 5 分钟后自动息屏，默认 1 分钟，也可选常亮。战斗时保持亮屏，下键仍用于转向。

息屏后按上、下或确定键唤醒，第一次按键只负责亮屏。保存失败时可再次长按确定重试。如果仍然失败，将返回游戏，本次更改仅在当前运行期间生效。

运行 `./tools/preview_settings.sh` 可用 C 编译器和 FFmpeg 在 `build/settings/` 生成设置页预览。

## 画面与道具

- 顶部依次是波次、剩余敌车数、得分和电池电量。电量暂时不可用时隐藏电池。底部是生命、道具剩余时间和操作提示。
- 青色锤子召唤旋转星锤。金色 S 增加弹幕密度并允许打破钢墙。蓝色时钟暂停敌车和敌方光弹。粉色爱心补充生命和短时间护盾。
- 体感开局或继续时会重新校准。校准超时或传感器断连时游戏暂停并切换到按键模式，按确定即可继续。最高分在游戏结束时写入设备。

## 电脑测试与预览

在 macOS 或 Linux 准备好 Bash、C11 编译器和 Python 3.9+。生成预览需要支持 libx264 的 FFmpeg。

```sh
./tools/validate.sh --static
./tools/preview.sh
```

测试包含三关正常输入通关、碰撞与道具、体感与按键、音效、局部刷新和完整固件的校验逻辑。预览使用游戏本身的逻辑、绘制函数和合成音效，用模拟输入录制。输出在 `build/orbit-guard.mp4`、`build/orbit-guard.gif` 和 `build/contact.png`。预览采用每秒 40 帧，设备实际帧率以串口统计为准。

## 构建与设备

目标为 FoloToy AI Passport，ESP32-C3，8 MB Flash。安装 ESP-IDF 5.5.3 后，先激活环境，或将 `AI_PASSPORT_IDF_ROOT` 指向安装目录。构建器默认尝试 `$HOME/esp/esp-idf-v5.5.3`。

```sh
./tools/build.sh
```

构建脚本调用完整的 `tools/validate.sh`，从 `sdkconfig.defaults` 生成独立配置。产物 `build/FoloToy-AI-Passport-full.bin` 是用于地址 `0x0` 的合并镜像。匹配的 ELF、MAP 和分区信息保存在 `build/firmware/<sha256>/`。写入完整镜像会替换设备现有玩法，可能重置设置和纪录。

## 英文版

默认构建为中文。英文界面、状态提示和串口日志可单独构建，输出位于 `build/en/`，与中文文件分开保存。

```sh
ORBIT_LANG=en ./tools/validate.sh --static
ORBIT_LANG=en ./tools/preview.sh
ORBIT_LANG=en ./tools/build.sh
```

英文版的完整固件是 `build/en/FoloToy-AI-Passport-full.bin`。英文文字素材已包含在项目中，需要重新生成时运行 `python3 -B tools/lettering.py --en`。

## 代码和美术

- [逻辑](main/game.c) 每 10 毫秒更新一次。敌车、光弹、特效均使用固定容量数组。关卡和绘制相互独立。
- [绘图](main/paint.c) 将 RGB565 像素直接送至显示屏。两个 16 行缓冲区共 15 KiB，逐带计算更新区域。无需 LVGL、PSRAM 或整屏帧缓冲。
- [体感](main/tilt.c) 用三轴重力读数测量相对倾角，通过低通滤波、回正阈值和连续确认减少误触。[音效](main/sfx.c) 为 16 kHz 单声道合成音，独立任务输出至扬声器。
- 原创图形由 [精灵脚本](tools/orbit_sprites.py)、[主视觉脚本](tools/hero_sprite.py) 生成。用 Python 3 运行对应脚本可以更新已随源码附带的资源，主视觉脚本需要 Pillow。[字体脚本](tools/lettering.py) 另需 Pillow，`ORBIT_FONT_DIR` 指向含 SourceHanSansCN-Heavy.otf、SourceHanSansCN-Medium.otf 的目录。正常编译不需要字体。
- 视觉和操作参考所提供的视频。没有打包原视频、录音或游戏 ROM。沿用 [AI Passport](https://github.com/FoloToy/ai-passport) 的 BSP 和[云桥疾跑](https://github.com/lewangdev/skyrail-dash)的显示、音频和输入基础，保留上游 [MIT 许可](LICENSE)。
