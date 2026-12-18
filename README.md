# SuperManager · Unreal Engine 5.9

[English](#english) · [简体中文](#简体中文)

## English

SuperManager is an editor plugin for creating materials, arranging actors and cleaning up assets. This repository includes the plugin and a UE 5.9 C++ host project.

[Materials](#quick-material-creation) · [Actors](#quick-actor-actions) · [Selection lock](#actor-selection-lock) · [Assets](#quick-asset-actions) · [Folder cleanup](#advance-deletion) · [Setup](#getting-started)

### Quick Material Creation

Select a set of Texture2D assets in the Content Browser. Enable **Create Material Instance** to create the material and its instance in one pass.

![Three brick textures become a material and a material instance](Docs/Images/MaterialCreation.gif)

The generated graph uses the packed texture’s red, green and blue channels for ambient occlusion, roughness and metallic respectively.

![Brick material preview and the three connected texture samples](Docs/Images/MaterialGraph.png)

#### Supported texture suffixes

Edit these defaults under **Supported Texture Names**. Matching ignores case and uses the last recognized suffix followed by an underscore or the end of the asset name. For example, `_nor_gl_2k` matches `_nor`.

| Texture | Default suffixes |
| --- | --- |
| Base color | `_BaseColor`, `_Albedo`, `_Diffuse`, `_diff` |
| Metallic | `_Metallic`, `_metal` |
| Roughness | `_Roughness`, `_RoughnessMap`, `_rough` |
| Normal | `_Normal`, `_NormalMap`, `_nor` |
| Ambient occlusion | `_AmbientOcclusion`, `_AmbientOcclusionMap`, `_AO` |
| Packed ORM | `_ORM`, `_ARM`, `_OcclusionRoughnessMetallic` |

#### Channel Packing Type

| Mode | How the tool handles AO, roughness and metallic |
| --- | --- |
| **Auto** (default) | Prefers ORM when both packed and separate maps are selected. Falls back to separate maps when no ORM texture is found. |
| **None** | Uses separate textures for each input. |
| **ORM** | Reads one packed texture with R = AO, G = roughness and B = metallic. |

Base color and normal maps work in all three modes. **Packing Hint** previews the choice. If only the other layout is available, the tool asks before switching for this operation.

#### Automatic material names

Turn off **Custom Material Name** to preview the name as you select textures. These three assets in the demo produce **`M_castle_brick_02_red`** and, optionally, **`MI_castle_brick_02_red`**.

```text
T_castle_brick_02_red_diff_2k
T_castle_brick_02_red_nor_gl_2k
T_castle_brick_02_red_arm_2k
```

The tool removes the leading `T_`, the usage suffix and everything after it. It also strips a resolution immediately before the suffix, so `T_Brick_4K_ORM` becomes `M_Brick`. If the maps used by the active mode have different base names, select a single set or enter a custom name.

### Quick Actor Actions

**Grid Duplicate** counts the original as the first cell. A 3 × 3 grid creates eight copies. The demo applies random rotation to those copies. Linear duplication, uniform scale and location offsets are also available.

![A 3 by 3 grid is created and the eight new actors are rotated](Docs/Images/GridDuplicate.gif)

<details>
<summary>Select actors by name, mesh or material</summary>

Select one actor to suggest a name, then edit the keyword or click **Select By Name**. Combine **Replace**, **Add** and **Remove** to refine the selection. **Capture References** keeps the same mesh or material references while you change the selection.

![One TestActor becomes nine selected actors, then references are pinned and cleared](Docs/Images/ActorSelection.gif)

</details>

### Actor Selection Lock

Click the padlock in the World Outliner to prevent accidental selection. Locking a selected actor deselects it. Unlock it to select it again. The actor context menu and the default shortcuts **Ctrl + Alt + L** (lock selected) and **Ctrl + Alt + U** (unlock all) share the same state.

![Locking, attempting selection, unlocking and reselecting an actor](Docs/Images/SelectionLock.gif)

### Quick Asset Actions

Right-click selected assets and open **Scripted Asset Actions**. Add naming prefixes, duplicate assets or check the selection for unused assets.

![Add Prefixes adds T_ to three textures in the Content Browser](Docs/Images/QuickAssetActions.gif)

### Advance Deletion

Right-click a folder to open **Advance Deletion**, **Delete Unused Assets** or **Delete Empty Folders**. The last command keeps the selected folders and removes only empty subfolders.

![SuperManager commands in the Content Browser folder menu](Docs/Images/FolderMenu.png)

Filter the recursive list by unused assets or duplicate names. Click a row to locate the asset in the Content Browser. Check rows for batch deletion or delete a single row. The demo stops before deletion.

![Filtering all assets to unused candidates, selecting all and clearing the selection](Docs/Images/AdvanceDeletion.gif)

> **Before cleanup** — Filtering for unused assets or running folder cleanup can fix redirectors and save referencing packages before deletion is confirmed. Review the candidates in Unreal’s confirmation dialog. Assets loaded by dynamically constructed paths can escape reference checks.

### Getting started

1. Install Unreal Engine 5.9 and Visual Studio 2022 with the **Game development with C++** workload.

   For a command-line build with PowerShell 7, run `pwsh -NoProfile -File ./Scripts/build_editor.ps1 -GenerateProjectFiles` from the repository root with the editor closed. This replaces steps 2–4 and opens the project on success. Set `UE_ENGINE_ROOT` to your UE 5.9 installation directory if detection fails.
2. Right-click `ExtendEditor.uproject` and choose **Generate Visual Studio project files**.
3. Open `ExtendEditor.sln`, select **Development Editor** and **Win64**, and build the `ExtendEditor` project.
4. Open `ExtendEditor.uproject`. Enable **SuperManager** in **Edit → Plugins** if needed.
5. In the Content Browser settings, enable **Show Plugin Content**. Open **Plugins → SuperManager**, right-click `WBP_QuickActorActions` or `WBP_QuickMaterialCreation` and select **Run Editor Utility Widget**.
6. If **Scripted Asset Actions** is missing, open `BP_QuickAssetActions`, check **Class Defaults → Asset Support → Supported Classes** for `Object`, then **Compile** and **Save** to refresh the registry.

The recordings use local test assets and an isolated project copy. The host project's root `Content/` is ignored by Git. Use your own test map and textures.

### Technical overview

| Feature | Editor integration |
| --- | --- |
| Quick Asset Actions | Blutility discovers a Blueprint derived from a C++ asset utility. |
| Folder cleanup | A Content Browser menu extension and a dockable Slate tab share the asset cleanup service. |
| Actor and material tools | Editor Utility Widgets provide the controls. C++ handles selection, transforms, texture parsing and graph creation. |
| Selection lock | A shared editor subsystem connects menu commands, shortcuts and the Outliner column. |

### Project layout

- `Plugins/SuperManager/` contains the plugin source, utility Blueprints and icons.
- `Scripts/` contains the editor build script and the Python layout setup for Quick Actor Actions.
- `Config/` holds shared project defaults. `.clang-format` defines the C++ formatting rules.

## 简体中文

SuperManager 是一个 UE 5.9 编辑器插件，用于从纹理生成材质、批量布置场景对象和清理资产。仓库包含插件和可用于运行插件的 C++ 工程。

[材质生成](#快速创建材质) · [批量操作](#批量操作场景对象) · [选择锁](#场景选择锁) · [资产操作](#快捷资产操作) · [目录清理](#资产筛选与目录清理) · [安装](#快速开始)

### 快速创建材质

在内容浏览器中选中一组 Texture2D 纹理。勾选 **Create Material Instance**，即可同时生成材质和材质实例。

![从三张砖墙纹理生成材质和材质实例](Docs/Images/MaterialCreation.gif)

下图是这次生成的材质图。打包纹理的 R、G、B 通道分别接入环境光遮蔽、粗糙度和金属度。

![砖墙材质预览与三组纹理采样节点的实际连接](Docs/Images/MaterialGraph.png)

#### 支持的纹理后缀

可在 **Supported Texture Names** 中修改下表的默认值。匹配时忽略大小写，优先采用名称中最后一个符合条件的后缀。后缀后面可以是下划线，也可以直接结束，所以 `_nor_gl_2k` 能匹配到 `_nor`。

| 纹理用途 | 默认后缀 |
| --- | --- |
| 基础色 | `_BaseColor`、`_Albedo`、`_Diffuse`、`_diff` |
| 金属度 | `_Metallic`、`_metal` |
| 粗糙度 | `_Roughness`、`_RoughnessMap`、`_rough` |
| 法线 | `_Normal`、`_NormalMap`、`_nor` |
| 环境光遮蔽 | `_AmbientOcclusion`、`_AmbientOcclusionMap`、`_AO` |
| ORM 通道打包 | `_ORM`、`_ARM`、`_OcclusionRoughnessMetallic` |

#### 三种通道打包模式

| Channel Packing Type | 如何读取环境光遮蔽、粗糙度和金属度 |
| --- | --- |
| **Auto**（默认） | 同时选中打包纹理和独立纹理时优先使用 ORM。没有识别到 ORM 时使用独立纹理。 |
| **None** | 分别从独立纹理读取各项数据。 |
| **ORM** | 从同一张纹理读取，R 为环境光遮蔽，G 为粗糙度，B 为金属度。 |

三种模式都支持基础色和法线纹理。**Packing Hint** 会实时显示识别结果。如果选中的纹理只适用于另一种打包方式，工具会先询问是否在本次创建时切换模式。

#### 自动推导材质名称

关闭 **Custom Material Name** 后，选中纹理即可预览材质名。演示中的三张纹理会生成 **`M_castle_brick_02_red`**，勾选创建实例后还会生成 **`MI_castle_brick_02_red`**。

```text
T_castle_brick_02_red_diff_2k
T_castle_brick_02_red_nor_gl_2k
T_castle_brick_02_red_arm_2k
```

工具会去掉开头的 `T_`，从用途后缀处截断，保留 `02_red` 这类版本和颜色信息。紧挨用途后缀之前的分辨率也会被移除，例如 `T_Brick_4K_ORM` 会生成 `M_Brick`。如果当前模式下参与命名的纹理没有统一名称，请只选一套纹理，或开启自定义命名。

### 批量操作场景对象

**Grid Duplicate** 会把原对象算作第一个格子。演示中，3 × 3 的网格生成了 8 个副本，随后只对这些副本执行随机旋转。工具还支持线性复制、随机等比缩放和位置偏移。

![创建网格并随机旋转八个新副本](Docs/Images/GridDuplicate.gif)

<details>
<summary>按名称、网格体或材质组合选择</summary>

选中对象后，工具会自动推导名称。可以修改关键词，再点击 **Select By Name**。通过 **Replace、Add、Remove** 组合筛选条件。点击 **Capture References** 固定参考对象后，即使当前选择发生变化，仍能按原参考对象的网格体或材质匹配。

![从一个 TestActor 扩展到九个，再固定和清除参考对象](Docs/Images/ActorSelection.gif)

</details>

### 场景选择锁

点击世界大纲中的锁图标可以防止误选。锁定会取消当前选中状态，解锁后即可再次选中。Actor 右键菜单、世界大纲和快捷键共用同一份锁定状态。默认快捷键为 **Ctrl + Alt + L**（锁定选中对象）和 **Ctrl + Alt + U**（全部解锁）。

![锁定对象、尝试选择、解除锁定并再次选中](Docs/Images/SelectionLock.gif)

### 快捷资产操作

在内容浏览器中右键选中的资产，打开 **Scripted Asset Actions**，即可批量添加前缀、复制资产或检查选中资产中有哪些未被引用。

![使用 Add Prefixes 为三张纹理添加 T_ 前缀](Docs/Images/QuickAssetActions.gif)

### 资产筛选与目录清理

右键文件夹即可打开 **Advance Deletion**，也可以直接选择 **Delete Unused Assets** 或 **Delete Empty Folders**。清理空目录时会保留选中的文件夹，只删除其中的空子目录。

![内容浏览器文件夹右键菜单中的三个插件入口](Docs/Images/FolderMenu.png)

列表包含子目录中的资产，可筛选未使用或重名资产。点击一行可在内容浏览器中定位，勾选后可批量删除，也可以单行删除。演示只展示筛选、全选和取消全选，未执行删除。

![筛选未使用资产、全选候选项并清除勾选](Docs/Images/AdvanceDeletion.gif)

> **清理前请注意**：切换到未使用资产筛选或执行文件夹清理时，工具可能在删除确认前修复重定向器并保存引用它们的包。运行时动态拼接路径加载的资产可能不会被引用检查识别，请在 UE 原生删除窗口中复核候选项。

### 快速开始

1. 安装 Unreal Engine 5.9 和 Visual Studio 2022，并在 Visual Studio 安装程序中选择 **使用 C++ 的游戏开发** 工作负载。

   也可以关闭编辑器后，在仓库根目录运行 `pwsh -NoProfile -File ./Scripts/build_editor.ps1 -GenerateProjectFiles`，通过 PowerShell 7 完成第 2–4 步。构建成功后会自动打开项目。若未识别引擎，可将 `UE_ENGINE_ROOT` 设为 UE 5.9 安装目录。
2. 右键点击 `ExtendEditor.uproject`，选择 **Generate Visual Studio project files**。
3. 打开 `ExtendEditor.sln`，选择 **Development Editor** 和 **Win64**，然后构建 `ExtendEditor` 项目。
4. 打开 `ExtendEditor.uproject`。如有需要，在 **Edit → Plugins** 中启用 **SuperManager**。
5. 在内容浏览器设置中启用 **Show Plugin Content**。进入 **Plugins → SuperManager**，右键 `WBP_QuickActorActions` 或 `WBP_QuickMaterialCreation`，选择 **Run Editor Utility Widget**。
6. 如果未显示 **Scripted Asset Actions**，打开 `BP_QuickAssetActions`，确认 **Class Defaults → Asset Support → Supported Classes** 中包含 `Object`，再执行 **Compile** 和 **Save** 刷新资产注册表。

演示使用了本地测试资产和独立的项目副本。工程根目录的 `Content/` 已被 Git 忽略，试用时请准备自己的测试地图和纹理。

### 技术概览

| 功能 | 编辑器扩展方式 |
| --- | --- |
| 快捷资产操作 | Blutility 发现继承自 C++ 资产工具类的蓝图，并生成右键菜单。 |
| 目录清理 | 内容浏览器菜单扩展和可停靠的 Slate 标签页共用资产清理服务。 |
| Actor 与材质工具 | Editor Utility Widget 提供界面，C++ 负责选择、变换、纹理解析和材质图构建。 |
| 选择锁 | 编辑器子系统统一管理状态，连接菜单、快捷键和世界大纲列。 |

### 项目结构

- `Plugins/SuperManager/` 存放插件源码、工具蓝图及图标。
- `Scripts/` 存放编辑器构建脚本和 Quick Actor Actions 的 Python 布局脚本。
- `Config/` 存放共享工程配置，`.clang-format` 定义 C++ 格式规则。
