# OVERPASS 03 · 环城高速

一场给深夜开的街机赛车。沿环形匝道起步，穿过暖色隧道，在红色钢桥上冲刺。单圈 2.126 公里，四车同场，两圈决胜。三辆对手车会按弯道调整车速、寻找超车空隙。

[17 秒实机演示](Preview/Overpass03.mp4) · [起点实拍](Preview/NightLoop.png) · [项目参考图](9dfc3cefa97b0b620be936420ece2964.jpg)

![环形高架下的发车区](Preview/NightLoop.png)

## 开始比赛

**从 GitHub 克隆后**，在安装了虚幻引擎 5.8 和 Xcode 的 Apple Silicon Mac 上双击 **Play.command**。首次启动会编译 C++ 模块。也可以先运行 `Tools/build.sh`，再打开 **Overpass.uproject** 并点「播放」。

**已有本地打包版本**时，直接双击 **Dist/Mac/Overpass.app**。仓库不包含应用包，可用 `Tools/package.sh` 在本机生成。

按 Enter 发车，倒计时期间可以提前按住 W。高速进弯前轻踩刹车，入弯后短按空格配合方向键甩尾。松开 Shift 时氮气会慢慢恢复，漂移可以加快恢复。第二次通过终点后会显示名次、总成绩和最快单圈，个人最佳总时间自动保存在本机。

| 按键 | 功能 |
| --- | --- |
| Enter | 发车、再跑一场 |
| W / S 或 ↑ / ↓ | 加速、刹车 |
| A / D 或 ← / → | 左右转向 |
| 空格配合转向 | 手刹漂移 |
| Shift | 使用氮气 |
| C | 低机位、远机位切换 |
| H | 隐藏或显示界面，起点也可用 |
| M | 打开或关闭 Lo-fi 音乐 |
| P / Esc | 暂停或继续，编辑器内建议按 P |
| R / Tab | 重新比赛、返回起点 |
| ⌘ Q | 退出 Mac 应用 |

## 美术和声音

以项目里的夜间高架图为构图和配色参考。追车镜头靠近路面，蓝紫色大面积暗部衬出橙色钠灯与红色尾灯。车体按分色面建模，玻璃反光按行驶距离分段变化。画面通过深度描线、柔焦、轻微色偏和每秒更新 12 次的颗粒模拟旧赛璐珞动画的放映质感。赛道、车辆、镜头和输入持续实时更新。背景音乐、引擎、倒计时和轮胎声通过游戏内的合成器生成。

## 工程结构

- 地图位于 `Content/Maps/NightLoop.umap`。编辑器里的预览对象负责展示场景，运行时由 `ANightDriver` 生成赛车场景。点「播放」能看到完整的镜头和后期。
- `Source/Overpass/Circuit.cpp` 管理赛道、驾驶、对手、碰撞和计时。采用沿封闭曲线的街机驾驶模型，带转向辅助。
- `City.cpp`、`Coupe.cpp` 和 `Geometry.h` 生成三维几何。`RaceGame.cpp`、`RaceHUD.cpp`、`Synth.cpp` 分别负责镜头和操作、界面、声音。
- `Content/Art` 已包含可直接使用的材质。修改 `Tools/materials.py` 或 `Tools/CelTransfer.ush` 后，关闭编辑器并运行 `Tools/assets.sh` 重建材质。普通游玩无需运行脚本。
- `Tools/build.sh` 编译编辑器模块。`Tools/check.sh` 通过 UE 玩家控制器模拟按键，验证完整两圈及重新开始，结果写入 `Saved/Check.log`，不会更新个人纪录。
- `Tools/package.sh` 生成本地 Mac 应用。`Tools/reel.sh` 需要 FFmpeg，会以固定时间步自动驾驶并导出同一场比赛的三段画面和合成音轨。演示经过剪接，界面在第一段隐藏。
- 脚本默认使用 `/Users/Shared/Epic Games/UE_5.8`，如安装在别处，设置环境变量 `UE_ROOT` 指向包含 Engine 的目录。
