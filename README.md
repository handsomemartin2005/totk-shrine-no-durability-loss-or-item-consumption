# 王国之泪 · 神庙解谜消耗保护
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
