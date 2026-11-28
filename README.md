# totk-shrine-practice
《王国之泪》PC Recomp 1.2.1 神庙练习模组，开发中。目标是在神庙内使用武器、木箭和附加材料时保留原有数量，离开神庙后恢复正常消耗。

当前提供只读的兼容性检查。游戏内功能和安装包尚未发布。检查通过表示本地程序与已知指令匹配，仍需实机验证场景判断和实际扣除路径。

在 PowerShell 中，从本仓库根目录运行以下命令。把 `$game` 换成本机安装目录。

```powershell
$game = 'D:\GAME\TotK-Recomp-1.2.1'
& "$game\build-kit\python\python.exe" .\check_build.py $game
```

场景判断的候选位置来自 [Ultimate Ascend](https://github.com/afiaka87/totk-mods/tree/main/ultimate-ascend)，耐久、木箭及左纳乌装置位置参考 [MyNXCheats](https://github.com/Arch9SK7/MyNXCheats)。附箭材料需要独立验证。验收时应对照神庙内、传送到野外后、直接读取神庙内存档三种情况，并用最后一支箭和最后一个材料检查物品栏。
