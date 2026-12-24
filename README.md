# -

轮子编译 GitHub Actions

## build-comfyatmosphere-spellabove

- 源码：`comfyatmosphere/`（ComfyAtmosphere v0.17.1-alpha + 双通道夜景后处理）
- 工作流：`.github/workflows/build-comfyatmosphere-spellabove.yml`
- 触发：Actions → build-comfyatmosphere-spellabove → Run workflow
- 产物：`comfyatmos-spellabove`（`comfyatmos.dll`、`comfyatmos.ini`、`ComfyAtmosphere/`）

### 夜间技能亮度

夜晚压暗只作用于世界通道 W；识别到的加色技能特效（固定管线粒子/地面法阵/光带与 M2 技能模型）
进入独立通道 E，在世界深度遮挡测试后，于夜景后处理之后加回画面，因此不再随夜色变暗。

设置：`[night] keepSpells = 0..100`（默认 100），游戏内中文滑块“夜间技能亮度”（`comfyNightKeepSpells`）。
