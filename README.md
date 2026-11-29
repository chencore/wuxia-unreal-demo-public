# 雨歇集市 · 竹庭试剑

基于 Unreal Engine 5.8 和 Blender 的单机第三人称武侠 Demo。操控侠客穿行古代集市，到茶摊接下委托，或到北侧石碑挑战两波对手。主角和守卫使用浅青与深色两套服饰，支持三段剑招、闪避、格挡和弹反。

![侠客在雨歇集市的实机画面](Docs/xiake-rain-market.jpg)

## 启动

1. 安装 Unreal Engine 5.8、对应平台的 C++ 工具链和 Python 3。本仓库在 macOS 和 UE 5.8.4 上验证。
2. 在仓库根目录编译。Mac 示例中的引擎目录按本机安装位置填写。

   ```sh
   python3 Tools/project.py build --engine "/Users/Shared/Epic Games/UE_5.8"
   ```

3. 打开 [WuxiaDemo.uproject](WuxiaDemo.uproject)，点击 **Play**。默认地图是 `/Game/Wuxia/MarketPolish/Maps/L_RainMarket`。原竹庭关卡位于 `/Game/Wuxia/Maps/L_BambooCourtyard`。

也可以设置 `UE_ROOT` 后用 `python3 Tools/project.py open` 启动。需要测试 **Esc** 暂停时使用 Standalone Game，因为编辑器可能把 Esc 用于结束 PIE。

开启试剑后，右上角显示本轮计时、当前波次和剩余对手。胜负结算会显示用时、击败人数和通过波次。暂停不计时，重开会清空本轮数据。

| 输入 | 操作 |
| --- | --- |
| WASD / 鼠标 / 滚轮 | 移动 / 转视角 / 调整镜头距离 |
| Shift / 空格 | 奔跑 / 闪避 |
| 左键 / 右键 | 出剑或续接连招 / 按住格挡，临击按下可弹反 |
| Q / Tab | 剑气 / 锁定目标 |
| E / Esc / Enter | 交互 / 暂停 / 暂停或结算时重开 |

## 代码导读

- [Core](Source/WuxiaDemo/Core) 绑定 Enhanced Input，负责角色、相机、交互和菜单输入。
- [Characters](Source/WuxiaDemo/Characters) 组装角色组件，处理锁定、交互和动作表现。可在角色蓝图里绑定自己的骨骼网格和动画。
- [Combat](Source/WuxiaDemo/Combat) 包含独立 C++ 战斗规则、属性和 Unreal 碰撞检测。招式、敌人和试剑波次可以通过 [Data Asset](Source/WuxiaDemo/Combat/WuxiaData.h) 调整。
- [AI](Source/WuxiaDemo/AI) 与 [Trial](Source/WuxiaDemo/Trial) 负责敌人行动、波次、胜败与重开。在新地图里需要配置试剑导演，并检查生成点、重开坐标和导航。
- [Market](Source/WuxiaDemo/Market) 保留茶商支线和对话逻辑，可在自建关卡放置并关联茶商和茶包 Actor。
- [UI](Source/WuxiaDemo/UI) 用原生 Canvas 绘制宋体、墨色 HUD 和宣纸对话卡片。

## 测试和资产重建

```sh
python3 Tools/project.py test --sanitize
python3 Tools/project.py engine-tests --engine "/Users/Shared/Epic Games/UE_5.8"
```

第一条命令运行可脱离 Unreal 的规则测试，并检查 FBX、清单和 Python 语法。第二条运行 Unreal 自动化测试，报告在 `Saved/Automation`。

庭院源文件位于 [ArtSource](ArtSource)，Blender 和 Unreal 的 Python 脚本位于 [Tools](Tools)。若要修改并重建庭院，可以用 Blender 运行 `Tools/Blender/build_courtyard.py`，再运行 `python3 Tools/project.py setup --engine <UE 安装目录>`。重建会刷新生成资产并替换带 `WuxiaGenerated` 标签的地图对象，建议保存自己的地图副本后再执行。

## 集市和侠客源文件

[C1794 集市](ArtSource/C1794/AncientMarket.blend)与同目录的 SourceTextures 共同构成可编辑场景。[侠客源场景](ArtSource/Quality/Xiake.blend)包含角色、骨架和基础动作。用 Blender 打开侠客场景并运行 `Tools/Blender/polish_xiake_motion.py` 可重新生成游戏动作，在生成的 XiakeMotion.blend 中运行 `Tools/Blender/build_xiake_defense.py` 可生成格挡、弹反和重斩。随后在 Unreal 编辑器运行 `Tools/Unreal/import_xiake_motion.py` 导入。衣料纹样的生成脚本为 `Tools/UI/build_xiake_brocade.py`，使用 Pillow 和 NumPy。

## 许可

项目原创代码、文档和庭院资源采用 [MIT](LICENSE)。宋体的许可和资产来源见 [第三方资源说明](Docs/THIRD_PARTY.md)。运行与打包需要另行安装 Unreal Engine。
