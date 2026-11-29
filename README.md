# 王国之泪 PC 版 · 装备耐久编辑与神庙保护

## 装备耐久编辑

在 **F1 → 游戏 → 调整装备耐久度** 选择武器、弓或盾。可以实时修改耐久数值，或为该装备单独打开「无限耐久」。岩石巨人盾默认锁定。自定义开关在当前会话按槽位和装备名称生效，改变槽位内容后需要重新选择。

## 安装

需要 Windows x64、已完成本地编译的 TotK PC Recomp `0.5.0+afae80c9` 和游戏 `1.2.1`。安装时会从固定版本的上游仓库读取 runtime 源码，并用你本机的编译缓存链接。首次启动前，安装器会从 `totk.ini` 指定的现有存档目录复制一份独立存档。

在 PowerShell 中进入本仓库，修改游戏安装路径后执行。

```powershell
$game = 'D:\GAME\TotK-Recomp-1.2.1'
& "$game\build-kit\python\python.exe" .\install_durability.py $game
& "$game\Start-totk-durability.cmd"
```

每个模组有独立的可执行程序和启动入口。运行所需的游戏资料由安装器从玩家本机读取。

## 神庙解谜消耗保护

《王国之泪》PC Recomp 1.2.1 神庙练习模组，开发中。目标是在神庙内使用武器、木箭和附加材料时保留原有数量，离开神庙后恢复正常消耗。

当前提供实验版源码安装器。它使用玩家已有的 Windows PC Recomp 1.2.1 编译缓存，在游戏目录生成独立的 `totk-shrine-practice.exe`。启动该程序后，模组在相关的耐久计算和单个道具扣除时调用游戏自身的神庙判断，无需手动切换。木箭、附箭材料、武器及不同神庙类型的实际表现仍待游玩验证。原版入口为 `totk.exe`。

在 PowerShell 中，从本仓库根目录运行以下命令。把 `$game` 换成本机安装目录。

```powershell
$game = 'D:\GAME\TotK-Recomp-1.2.1'
& "$game\build-kit\python\python.exe" .\check_build.py $game
& "$game\build-kit\python\python.exe" .\install.py $game
Start-Process -WorkingDirectory $game -FilePath "$game\totk-shrine-practice.exe"
```

场景判断的候选位置来自 [Ultimate Ascend](https://github.com/afiaka87/totk-mods/tree/main/ultimate-ascend)，耐久、木箭及左纳乌装置位置参考 [MyNXCheats](https://github.com/Arch9SK7/MyNXCheats)。附箭材料需要独立验证。验收时应对照神庙内、传送到野外后、直接读取神庙内存档三种情况，并用最后一支箭和最后一个材料检查物品栏。

基于 [TotK PC Recomp](https://github.com/valentderah/totk-pc-recomp/tree/afae80c908ab9fc9cdbafa9ed5295c946d80aa21) 的 Windows 构建缓存。

## 相关模组

[地图选点传送](https://github.com/handsomemartin2005/totk-map-travel) · [装备追踪](https://github.com/handsomemartin2005/totk-equipment-tracker)
