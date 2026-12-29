[English](./README.md) · **简体中文**

# Minecrash

*一款用 C++ 编写的轻量经典扫雷游戏。*

> Will you crash the mines, or will the mines crash you? Either way, C++ crashed the developer first. 😾

## AI Usage

GUI 由 LLM 全权编写，作者负责后端逻辑和试玩。

## Preview

<p align="center">
  <a href="./static/preview-default.png"><img src="./static/preview-default.png" width="34%" alt="默认主题下的 16 × 16 中级棋盘，部分格子已翻开，红旗和问号标出可疑位置"></a>
  <a href="./static/preview-christmas.png"><img src="./static/preview-christmas.png" width="63%" alt="圣诞主题下的高级棋盘，圣诞树和拐杖糖散布在数字旁，第 7 行第 14 列踩中的礼物盒以红色高亮"></a>
</p>

左侧为默认主题，右侧为[扩展主题](https://github.com/KaguraNaku/minecrash-ext/tree/main/themes/christmas)。

## Build & Run

- 支持 C++26 和 `std::inplace_vector` 的编译器及标准库。
- CMake ≥ 3.25
- Ninja
- Qt 6 Widgets & LinguistTools
- Qt 6 Multimedia（仅构建音频扩展时需要）

```bash
cmake --preset release
cmake --build --preset release
./build/release/minesweeper
```

更多扩展主题在 [Minecrash EXT](https://github.com/KaguraNaku/minecrash-ext)。你也可以参考其中的主题，设计自己的主题。

```bash
git submodule update --init -- ext
cmake --preset packages
cmake --build --preset packages
./build/packages/minesweeper
```

## How to Play

玩法和 Windows 上的 Minesweeper 或者 KDE 上的 KMines 类似。

## Memory Usage Compared with KMines

测试环境为 x86-64，Intel Core i5-12600KF，Arch Linux 7.3.8-zen1。

| 指标 | Minecrash | KMines | 降幅 |
|---|---:|---:|---:|
| RSS | **133.39 MiB** | 316.72 MiB | 57.88% |
| PSS | **34.88 MiB** | 210.46 MiB | 83.43% |
| USS | **16.34 MiB** | 186.92 MiB | 91.26% |

数据来自 `/proc/<pid>/status`、`/proc/<pid>/smaps_rollup` 和 `/proc/<pid>/smaps`。

两者的 PSS 相差 175.58 MiB，其中约 96% 的差距来自匿名页（[`Pss_Anon`](https://docs.kernel.org/filesystems/proc.html#:~:text=Pss_Anon)）。

## Behind the Mines

在这件事之前，我先花了一些时间复习贝叶斯推断。我想到，扫雷虽然在生成棋盘的同时就已经布雷完毕了，但是从观测者的角度来看，格子底下是否有雷仍然是随机的。那么，每当我点开一个格子，形成一个新的观测，对应邻域内各个格子有雷的后验概率又如何呢？然后我又想到，从运筹学的角度来看，求解完全可以是一个整数线性规划问题。从存储的角度来看，这甚至可以是一个 COO 稀疏存储的问题。

好吧，其实我本来是想写一个求解器的。但是求解器总要有棋盘，接 KMines 又太麻烦了，所以我干脆自己写了一个。

对于算法的实现，我比较倾向于写 C++，因为这能让我更接近底层实现，深刻理解背后的数据结构。当然，还能获得更高效的存储和计算性能，尽管我之前写 C++ 的时间相对较少。

结果就是，我前前后后花了加起来一天左右的时间查清玩法、想好算法，再花好几天时间和 C++ 各种奇葩的存储结构和语法特性搏斗。我记得 [Robert Donner 当年写微软扫雷的时候](https://www.shacknews.com/article/120300/bet-on-black-how-microsoft-and-xbox-changed-pop-culture?page=4#:~:text=Donner%20got%20the%20idea)也觉得一个晚上或者一个周末就能搞定。结果他也写了好几天。

我现在更加坚定地认同 Linus 对 C++ 的评价——**HORRIBLE LANGUAGE**。我非常不理解，为什么一个现代语言应该支持的基本功能要到 C++26 才支持，使用的语法跨度几十年，写完又告诉我有更新的写法了。实在受不了了，引入了 clangd 和对应的格式化工具，又被迫学习了一轮。中途数次推倒重写底层实现，最后写出了一个自己还算满意的版本。

首先想到的是棋盘底层的存储。既然一个位置要么有雷，要么无雷，那么用一个位图就可以表示了。所以引入了 `std::bitset`。后面发现要在编译期按照最大预算确定固定的长度，即使根本用不到，太蠢了。所以换成了 `std::vector<bool>`。顺带一提，我觉得这个 `std::` 也真是蠢到姥姥家了。

原本使用 mines、flags、revealed 等好多张 bitset 来存储。对于 `maxRows * maxCols = 2500`，三张就要 7500 bits。不管难度再低，需要的格子再少，始终需要这么多 bits。哪怕我只是想玩一个 9×9 的简单模式，也要给我分配 2500×3 个 bit，蠢爆了。

我开始想，一个格子的 Flagged 和 Revealed 状态可以共存吗？似乎是互斥的。于是想着能不能用一张 bitset 表示这两个状态。随后我又发现，我们还要处理鼠标左键、右键、中键的点击事件，又会引入问号、快速展开等一系列特性。

于是我突然在想，点击有三种操作，那么对于一个格子，三种点击是否会产生不同的结果？比如对于一个问号的格子，左键就点开，右键就取消。对于插旗的格子，左键就没反应，右键又变成问号。每一个逻辑都去写 if，写得蠢，长得还丑，看起来也费劲。

那我们能不能把各个点击事件对不同格子状态的操作做成一个二维矩阵？画一张状态转移图，对于插旗的格子，左键的下一个状态是维持原状，右键则是问号。

那格子内部有什么状态呢？初始状态、插旗状态、问号状态、翻开状态。翻开状态下同时存在一颗雷就是踩雷，如果有旗子就翻不开。

所以对于格子的四种状态，我们可以给左键和右键各维护一张四状态转移表，根据格子的当前状态，查表获取下一个状态并更新。

| Action | Hidden | Flagged | Questioned | Revealed |
|---|---|---|---|---|
| Left Click | Revealed | Flagged | Revealed | Revealed |
| Right Click | Flagged | Questioned | Hidden | Revealed |

至于中键，只有对已经翻开的数字格子才有用，其他三种状态根本用不上，还需要额外判断邻域内的旗子数量，所以不值得再维护一张表，单独拿出来实现 Chord 就行了。

当然，我当时还没意识到这就是状态机。后来发现了，我只恨那些老头比我早出生了一百多年。

然后我开始想，4 个状态，维护 4 张 bitset 不是很麻烦吗？还要算上一张维护 mines 的。

$$
\log_2(4)=2
$$

那我为什么不能让 1 个逻辑位置对应 2 个物理 bit 位，往里面塞进去 4 个状态？然后又对着进制捣鼓了半天。

最后写了一个支持自定义位宽的 `SuperBitSet`，后来因为前面提到的固定长度问题，又改成了 `SuperBoolVector`。既然我已经知道枚举有多少种状态了，那我为什么还要自己指定存储的位宽？于是顺便让编译器自己算了。

```cpp
static constexpr auto bits_ =
    std::bit_width(static_cast<unsigned>(Cellstate::Count) - 1u);

SuperBoolVector<bits_> cellStates_;
```

这样我甚至不需要关心以后新增了多少种状态。

为了最大程度地抠出存储的比特位，我又费尽心思和各种无符号整数搏斗，被迫研究了一轮隐式类型转换和整数提升。我非常不理解为什么我明明指定了两个 `uint8_t`，运算的时候又给我提升成了 `int`。那我费尽心思指定类型干什么？

写了 Chord 和 Flood Fill，单独测试的时候又发现递归带来的栈帧开销。一个 50×50 的棋盘本身连 1 KiB 的有效数据都不到，极端情况下递归展开的模拟测试估算出来的栈空间开销却有 350 多 KiB。

考虑到我们致力于把这个游戏塞进智能门锁的伟大目标，我又被迫研究了 Lambda，搞了个显式栈，虽然丑点，但是大幅降低了 Flood Fill 批量展开时的内存开销。

后面又发现，原本我每次统计棋盘中的旗子数量、地雷数量、翻开的格子数量等等，都要把整个棋盘扫一遍。那我为什么不直接维护几个计数器？当然，这又要多花几个字节的存储空间。

结果加完之后测了一下，原本 Board 占用 88 字节，现在还是 88 字节。原来我加的两个 `uint16_t` 刚好把原本内存对齐空出来的 4 个字节给塞满了。还有这种好事？

然后又发现，我费尽心思把整个棋盘压缩到不到 1 KiB 的有效数据，结果在我的开发环境下，开局布雷用的 `std::random_device` 和 `std::mt19937` 两个对象加起来就要 10000 字节。

所以我决定把随机数生成器外包给操作系统，顺便把这部分以及 GUI 的实现外包给了 Codex。我觉得他学会了我的抠门习惯，连表情都是用贝塞尔曲线和椭圆现画的。

Codex 顺带改进了一下布雷算法，引入了 Floyd 无放回抽样。原本随机生成一个下标，如果这个下标已经有雷了，那就重新生成一个。现在连碰撞之后重新生成的过程都省了。

既然我要在 2500 个格子里面放 2400 颗雷，那我为什么不直接放 100 个没有雷的格子？

$$
\binom{2500}{2400}=\binom{2500}{100}
$$

现在看下来，自己的后端逻辑还有可以优化的空间，但是我已经用头发换来了自己的满意，所以日后再优化。回看自己写的后端逻辑，毫不避讳地讲，**堪称艺术品。**

我先是从 C 到 Java 学习业务开发，再从 Java 到 Python 接触爬虫和数据科学，现在都开始 Vibe Coding 了。我甚至担心这么下去，自己会逐渐失去对代码的掌控。

所以我又把我的数学书翻了出来，用一门极其抽象的语言实现一门极其抽象的科学。虽然很折磨，不过我还是很满意。

不过，我一开始只是想写一个求解器研究我的概率推断，一不小心整个棋盘都写出来了，概率推断求解器还没动工。

加班加点写出来，再作为 ext 吧。

---

本文由我的全职科研助理兼职人工智能顿巴斯（Dumbass）[^1]全权润色。因为写完非常满意，光顾着欣赏了，写出来的 README 非常跳跃。整理完机味还在可以接受的水平，遂决定发布。

## License

Minecrash 采用 [GNU 通用公共许可证第 3 版或后续版本](./LICENSE)（`GPL-3.0-or-later`）。

[^1]: 原名 Carl，因未能在规定时间内证明黎曼猜想，被作者授予「顿巴斯（Dumbass）」荣誉称号。由于其与作者打赌，承诺在猫年之前证明黎曼猜想，故作者决定于猫年恢复其正式名称。
