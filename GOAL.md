# 当前开发目标

让一名玩家带队，在 5.4.8 的五人副本和团队副本里，看到机器人按职责处理首领机制。以 AzerothCore 的 mod-playerbots 为参照，先补能从本服战斗脚本、模板和法术数据确定的缺口。每次只做一个副本的一项机制，验收后再切换。

## 确认可移植的独立行为

**2026-12-27 复核结果**　6 个团本有 7 项可独立移植的行为，五人本本轮没有新增项。已核对 AC 的注册、触发、动作与限制，以及 5.4.8 的战斗脚本、世界库、DBC 和可用接口。7 项已分别提交并实测。三龙分场记录，共 9 条结果，待维护者验收。勾选只代表验收通过。

| 编号 | 副本 | 可以独立移植的行为 | 结束或不触发的条件 |
| --- | --- | --- | --- |
| BWL-01 | 黑翼之巢 469 | 费尔默、埃博诺克、弗莱格尔战中，非当前承伤者避开暗影烈焰正面 | 已在侧后方或变成首领当前目标 |
| BWL-03 | 黑翼之巢 469 | 两名坦克各拉一只死爪龙人护卫时，避开对方护卫的战争践踏 | 已拉开 16 码、任一护卫不再攻击对应坦克 |
| MC-01a | 熔火之心 409 | 古雷曼格战中，非坦克高层熔岩喷溅时后撤并暂停重新贴身 | 临时承伤时不拉走首领。低于 20 层、光环消失或首领生命值降至 10% 及以下时恢复接近 |
| KARA-03a | 卡拉赞 532 | 埃兰之影拉人后施放奥爆时散开，阻止普通移动把机器人带回去 | 距中心至少 22 码加自身战斗半径时停止后退，读条结束或中断解除限制 |
| GRU-02 | 格鲁尔的巢穴 565 | 非当前承伤者躲开格鲁尔的落石并避免折返，保留碎裂分散 | 离开附近落石影响范围、地面效果结束或成为当前承伤者 |
| HYJ-01a | 海加尔山之战 534 | 安纳塞隆施放地狱火时，附近队友避开被点名者 | 距点名者至少 12 码、读条结束或目标无效 |
| ICC-02 | 冰冠堡垒 631 | 点击女武神席瓦娜的穿刺之矛，解除队友的贯穿 | 已有队友正在拔同一支矛、不能取得 50307、矛已消失、队友脱困或自己被贯穿 |

**验收基线**　旧版 `8a9b032d` 上，费尔默朝向队长时猎人仍留在正面，古雷曼格战中武器战在 20 至 22 层仍未退离。席瓦娜中矛者死亡也会移除长矛，必须记录存活和恢复行动。三龙按 BWL-01a 费尔默、BWL-01b 埃博诺克、BWL-01c 弗莱格尔分开验证。

开发范围只取上表。带 `a` 的编号只涵盖原条目中可独立触发和结束的动作。下文其他编号、未勾选项和同场其他机制保留作候选或回归，需补证据才能进入开发。所有动作都要在脱战、死亡、换图和关掉副本策略后停止生效。

### 本轮团本回归记录

`8a9b032d` 为旧版对照。`60941092`、`4b2f3d26`、`e25766b3` 用于分项验证和问题复现。`490660d3` 覆盖六个团本。合并上游 `8ee17d8e` 后，用 `98a0d710` 复测海加尔山长时间战斗、黑翼之巢站位、埃兰读条中断和席瓦娜救援。最后两版之间七项策略代码未变。

使用[项目无头客户端](contrib/headless-client/)以 90 级法师带队，记录首领朝向、移动、动作、技能命中与光环。另用 [WoWCli](https://github.com/oiuv/WoWCli) 独立登录复核。队友均为 90 级机器人，人数指普通难度的团本规模。部分测试在对应地图临时生成首领、提高首领生命值或限制队伍输出。指定施法和自然施法分开记录。开关对照同时切换队友战斗和非战斗策略（`co`、`nc`），保持全服配置不变。

#### BWL-01a 费尔默

实测 · 武器战、兽王猎、神圣骑 / 40 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L367) `b46585a4`

战士与猎人移到首领正面偏约 97°、72°。首领转向圣骑士后，两次自然龙息（22539）都只命中圣骑士。关闭 `bwl` 后，首领面向队长，两次龙息都击中队长和猎人，猎人分别受到 4,417、4,471 点伤害。

WoWCli 在原刷点复测，猎人宠物承伤时，自然龙息的命中名单里只有宠物。

**待验**　复核灭团重试。

#### BWL-01b 埃博诺克

实测 · 武器战、兽王猎、神圣骑 / 40 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L367) `b46585a4`

战士、猎人、圣骑士分别偏离正面约 100°、117°、90°。另一次三轮自然龙息的命中和未命中名单中只有队长。关闭 `bwl` 后，一次 22539 同时命中队长、圣骑士和猎人。

WoWCli 复核时，首轮自然龙息仅击中承伤的猎人宠物。队长接过首领后，两人已分别偏离首领正面约 88°、99° 处，未重复移动，随后两轮都只命中队长。指定队长换位使首领急转后，战士首次响应距下次命中不足 1 秒，这次三人全中。战士继续侧移，随后两次龙息分别只命中当时承伤的法师、猎人。

**待验**　复核灭团重试。急转后的首轮仍可能来不及躲开。

#### BWL-01c 弗莱格尔

实测 · 武器战、兽王猎、神圣骑 / 40 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L367) `b46585a4`

近战、猎人、治疗均有侧移。转向时一次龙息同时击中圣骑士和队长。圣骑士移至偏离正面约 89° 后，下一轮只击中队长。关闭 `bwl` 后，一次 22539 同时击中猎人、武器战、队长，分别造成 4,369、4,982、4,553 点伤害。

WoWCli 观察到自然龙息先只击中猎人，队长接手后连续两次只击中队长。队长再次换位时，战士触发侧移，下一次读条前偏离首领正面约 105°，随后两轮也只击中队长。

**待验**　复核灭团重试。

#### BWL-03 双坦分离

实测 · 防战、防骑 / 40 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L318) `41626d30`

关闭 `bwl` 后，两只护卫相距约 5.6 码，三次战争践踏（24375）均击中两坦。重开后各坦后撤一次，护卫相距约 21.6 码，三次践踏各只击中自己的坦克。只有一只护卫、单坦拉两只或另一只转向法师或狂暴战时均不分拉。

WoWCli 复测时两坦均有移动，两只护卫相距约 15 码时，第一轮践踏分别只击中防战、防骑。之后两只护卫都改为攻击防战，分拉动作停止，护卫靠拢，随后有两次践踏同时击中两人。

**待验**　复核灭团重试。此项只处理两坦各自承伤时的站位，不接管仇恨分配。

#### MC-01a 古雷曼格

实测 · 武器战、神圣骑，另测防骑 / 40 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L118) `18c9a39f` `cd73106a`

战士两次自然叠至 20 层后退到距首领中心约 21 码，已修正后撤后立刻英勇飞跃回场的问题。首次从 19 层约 8.4 码处退开，30.03 秒后冲锋，重新从 1 层开始。第二次首领生命值从 22.6% 降至 8.1%，战士在减益消失前冲锋并使用致死打击。战士临时承伤至 50 层未拖走首领。关闭 `moltencore` 后 23 层仍打近战，重开后 26 层已退开。

神圣骑战斗中 20 次设为零法力，四次采样距首领约 15.6 码，使用法力药水和神圣恳求。关闭策略后再次清空法力也未近身。

WoWCli 复核战士 20 层时从距首领中心 13.4 码退到 21 码，随后冲锋并打出致死打击，重新贴到 7.5 码时为 2 层。首领剩 49,509 / 19,000,024 生命时，战士 26 层仍距中心约 5.3 码。

**待验**　换用能稳定触发缺蓝肉搏的远程职业做对照。拦截分支已有隔离断言，实战未分辨出差异。

#### KARA-03a 埃兰之影

实测 · 武器战 / 10 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L634) `815e9a18` `37801157` `4b2f3d26` `e25766b3`

前两轮发现撤离 22 码仍会受伤、墙面截断退路，已修正。首领两次自然拉人并读完 29973，战士均退到 23.5 码，奥爆都只命中队长。第二次 30035 减速命中战士，0.42 秒后开始退，8.79 秒后出圈，奥爆结束 0.20 秒后英勇飞跃回场。指定拉人和正常读条时，关闭 `karazhan` 只退到 2.76 码，受到 10,122 点伤害。开启时两处墙边均能出圈。定身 122 解除后才撤离。叠加火圈 29946 时按优先级保持站定，承受奥爆。起始距离 28 码时保持原位，未被命中。在合并版用原刷点和临时生成的首领各补测一次。两次均指定 29973 正常读条，法师用 2139 打断，战士在收到打断施法包后约 0.99 秒和 0.03 秒冲锋，均早于原定读条结束，未收到奥爆命中。另一次原计划打断的测试因目标别名冲突未发打断，不计入这两次结果。

WoWCli 在原刷点的三轮拉人未收到 29973 命中包，未计入。另指定拉人、减速和正常读条，战士从 0.9 码撤至 23.5 码，29973 只命中队长。

**待验**　复核灭团重试。

#### GRU-02 落石

实测 · 武器战 / 25 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L471) `1474087a` `abc19557`

两次自然落石点到战士，约 0.18 秒和 0.23 秒后避让。第一处从中心退到 10 码，第二处退到约 15 码。相隔 1.36 秒指定两个落点，撤到距两处约 19.7 和 14.9 码。关闭 `gruulslair` 后，通用避让仍生效，5.61 秒后尝试绕背。观察到 33525、39187、33652，碎裂分散仍执行。战士成为首领目标后没有再触发专属落石动作。

WoWCli 在原刷点记录到一次自然落石，战士 0.21 秒后开始避让，距落点约 14.2 码处保持至第 15 秒。另两次指定落石分别避至 15、12.8 码。

**待验**　复核灭团重试，击飞后的远距离位移未计为落石避让。

#### HYJ-01a 安纳塞隆

实测 · 武器战、兽王猎 / 25 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L552) `a82bfa61`

自然点名猎人时战士约 0.20 秒后移开，落地时距落点约 14.7 码。改点战士后，猎人约 0.91 秒后移开至 12.3 码。两次落地均为点名者扣 2,500，另一人未扣血。打断 31299 后未召唤。受控期间有一次无法移动，两人同时受伤。指定地狱火施放 31302，战士和队长各受 2,500 伤害，猎人未被命中。在合并版关闭 `hyjal` 时，点名猎人，8.5 码处的战士和猎人各失去 2,500 点生命。开回策略后，同样点名猎人，战士约 0.19 秒后响应并撤至 12.4 码。再次点名猎人时未重复避让。改点战士后，猎人约 0.95 秒后响应，落地时距冲击点 13.2 码。

WoWCli 以战士和法师双人复核。自然点名法师时战士从约 8.7 码撤到 12.9 码。再次指定点名法师时，约 0.12 秒后触发避让，3 秒内退到约 16.9 码。

**待验**　复核整场波次与灭团重试。落地后的副坦交接仍属于候选项。

#### ICC-02 席瓦娜

实测 · 防战、防骑、武器战、兽王猎 / 10 人 · [实现](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L728) `fb6f5262` `1607581d`

同一组三次穿刺，初版两人重复点击产生 6 件 50307，修订后只产生 3 件。另四次自然贯穿，防战与防骑各救对方两次，约 1.47 至 2.05 秒解救，存活且 71443 和矛均消失。玩家先点时只有玩家拿矛，持有 5 件的机器人不抢点。关闭 `icc` 后贯穿仍在，重开后救人。补测过程中，队长提前解除贯穿或在战士靠近途中死亡，均未收到战士施放 71462 的记录，场上长矛归零，战士物品数仍为 0。队长复活后重新中矛，战士从约 24 码外赶来，4.24 秒后完成 71462，贯穿与矛消失，只获得 1 件物品。再测救援途中让战士离开副本，4.5 秒后队长仍被贯穿，矛仍在，未触发隔图解救。手动解除光环后矛消失。

WoWCli 将武器战置于约 24 码外，队长两次承受 71443 并存活，71462 在 3.57 秒、1.41 秒后完成，矛消失，物品数依次从 0 增至 1、2。

**待验**　复核灭团重试。投矛破盾另计。

#### 负载与长测

使用相同的本机 500 机器人配置。下表每行是一段实战记录，列出最后一次连接数、`.server info` 的采样次数、各次世界循环均值的算术平均、所见最长帧和该策略成功动作回报数。耗时单位为毫秒。滚动窗口可能重叠。动作次数只计专属动作，不能等同于命中数或成功躲避次数。

| 测试片段 | 连接 | 样本 | 平均 | 最长 | 动作 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 三龙侧移 | 504 | 12 | 78.1 | 9940 | 17 |
| 护卫分拉 | 503 | 3 | 95.3 | 3853 | 2 |
| 古雷曼格后撤 | 502 | 18 | 65.2 | 12465 | 4 |
| 埃兰奥爆 | 503 | 5 | 75.8 | 781 | 3 |
| 格鲁尔落石 | 503 | 2 | 88.5 | 2302 | 5 |
| 席瓦娜救人 | 504 | 17 | 97.7 | 2044 | 4 |
| 海山战前 | 504 | 5 | 68.6 | 1410 | 0 |
| 海山长测关闭 | 503 | 20 | 83.6 | 7547 | 0 |
| 海山长测开启 | 503 | 20 | 92.5 | 55429 | 4 |
| 海山短测关闭 | 503 | 7 | 34.4 | 2825 | 0 |
| 海山短测开启 | 503 | 7 | 46.9 | 21802 | 1 |

`490660d3` 单独修复了[地狱火退场时重新攻击的问题](src/server/scripts/Kalimdor/CavernsOfTime/BattleForMountHyjal/boss_anetheron.cpp#L221)。在 `e25766b3` 上，17818 到期退场后仍可能在最终可见性更新中发动攻击，销毁时触发 `!m_attacking` 断言。关闭 `hyjal` 仍能观察到同一条攻击路径。改用 `IsWithinDistInMap` 保留 50 码范围，要求双方仍在世界内且同图同相位。合并版中，关闭和开启策略各验证了前三只自然到期的地狱火，最后一次存活采样在生成后 299.35 至 299.88 秒，均尚有生命值。两轮移除临时首领后复查，150 码内均为零只，未再触发断言。

**长帧仍需复测**　长测开启组的 55.429 秒长帧在下一次 31299 读条前已经记入统计。短测最后一组采样结束后到清场期间还记录到 144.229 秒长帧，同期主机可用内存一度降至 2 MiB。测试期间也观察到读盘等待。仅凭这组开关数据无法判断原因。

另从 `WorldUpdateLoop` 取 500 个机器人上线后的前 312 个窗口，以总耗时除以总循环次数。旧版和合并版分别为 34.0 和 54.1 毫秒，其中出现单帧超过 10 秒的窗口分别有 3 个和 17 个。旧版后续也出现过 126.658 秒长帧。两个版本的主机负载和战斗阶段不同。

合并版的三段连续测试分别截取 31 个完整统计窗口。黑翼之巢三龙战、双坦测试及清场、测试队伍下线后的每循环平均耗时依次为 34.9、49.0、63.8 毫秒，最长帧依次为 4.276、23.015、6.260 秒。下线后两次查询在线角色记录，均无人在这六个团本内。下一次需要控制主机负载和战斗阶段后复测。

**检查范围**　从实际 C++ 实现提取的 176 条隔离断言通过，涵盖触发阈值、目标失效、职责与动作限制。技能命中与脱险结果以各条实战记录为准。各团本均保留原策略开关，未新增全服开关。

## 暂缓移植 · 勇士的试炼（650 · TOC）

AC 的 [骑战权重](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Dungeon/TOC/TOCMultipliers.cpp#L21) 与上马动作共用 [FindMount](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Dungeon/TOC/TOCActions.cpp#L666)，优先本阵营的可用坐骑。本服[触发器](modules/mod_playerbots/src/strategy/dungeons/TOC/TOCTriggers.cpp#L71)要求附近两种坐骑都存在，[执行时](modules/mod_playerbots/src/strategy/dungeons/TOC/TOCActions.cpp#L215)另行选座。只补权重可能压住其他动作却无法上马。先对照单种坐骑、两种坐骑、满座和无坐骑，记录坦克、治疗、近战和远程的等级、职业、坐骑 GUID、可用座位、移动与动作顺序。

- **玩家操作**：一名玩家带四个机器人，通过正常入口进入勇士的试炼，在第一场骑战中让一名机器人失去坐骑。依次测试三种情况：附近有本阵营可点的空坐骑、仅有敌对或满座坐骑、没有坐骑。记录换枪、灭团重置和转入步战的过程。
- **适用对象**：地图 650 战斗中的机器人骑手。AC 见 [TOCStrategy.cpp](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Dungeon/TOC/TOCStrategy.cpp#L24)。本服 [TOCStrategy.cpp](modules/mod_playerbots/src/strategy/dungeons/TOC/TOCStrategy.cpp#L26) 已有 5 条触发动作，`InitMultipliers` 为空。5.4.8 测试世界库两类载具 35644、36558 各有 11 个刷新点，座位载具 486，点击法术 67830。
- [ ] **TOC-01 落马有空座**：复用现有 `ToCMountAction` 的候选条件，检查本阵营、可点击、可达、座位空闲。拿枪、装卸枪、重新上马和灭团重置可执行，普通追击、跟随和常规施法不抢占换乘。两个机器人约同一时刻选中一匹时，后到者重新选位，不反复点击满座目标。
- [ ] **TOC-02 骑乘中**：骑战动作能控制方向、冲锋、破盾、防御，常规步行和跟随不改写骑战路径。以服务端车辆座位、技能命中及移动轨迹为准。保留本服车辆冷却处理。
- [ ] **TOC-03 无空座及结束**：没有合格坐骑时不封死全部动作。退出骑战、转徒步战、死亡重进、离开 650 或换乘其他载具后，正常移动和职业技能恢复。只在战斗中失去载具且需要查找备用坐骑时缓存查询结果，参考 AC 的 500 ms，执行前重验座位。
- **通过条件**：普通和英雄各完成一次正常骑战转换及一次失败重试，保留一次无空座负例。能在两次转场中看见机器人稳定上马或恢复步战，无站桩、循环下马、错误换装。若对照显示通用引擎已完整处理这组情况，记录依据并移除重复目标。

## 对照范围与证据读法

对照版本为 [AC 主仓 Playerbot 020e207d7](https://github.com/mod-playerbots/azerothcore-wotlk/tree/020e207d7)、[mod-playerbots master 43b4ac64](https://github.com/mod-playerbots/mod-playerbots/tree/43b4ac64/src/Ai) 和移植前的 `oiuvbot@8a9b032d`（5.4.8，18414）。两份 AC 源码均与各自跟踪分支一致。从 `0eb4e85c` 到 `8a9b032d`，本服的 `strategy/dungeons/` 和 `strategy/raids/` 未改动。

从 [ApplyInstanceStrategies](modules/mod_playerbots/src/AI/PlayerbotAI.cpp#L567) 沿[五人本工厂](modules/mod_playerbots/src/strategy/dungeons/DungeonStrategyContext.h)、[团本工厂](modules/mod_playerbots/src/strategy/raids/RaidStrategyContext.h)查到[旧团本规则](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L967)。同一地图的策略可进入战斗和非战斗引擎，旧团本规则在触发与执行时均检查地图、存活和战斗状态。测试时对照 `AiPlayerbot.ApplyInstanceStrategies` 开关。以下 AC 目录相对 `src/Ai/Raid/` 或 `src/Ai/Dungeon/`，括号中的数字是地图号。

- **五人本**。22 个对应目录分别去掉注释，逐目录对 `*Strategy.cpp` 的 `NextAction` 与 `TriggerNode` 字符串首参去重再求和。两边均为 118 个动作名、114 个触发名。名字差异集中在塞泰克大厅（5 个动作、3 个触发器）和玛拉顿（1 个动作）。权重注册点 AC 59、本服 58，差在勇士的试炼。
- **团本**：AC 的 22 个团本目录中，20 张同版地图按目录去重后共计 732 个动作名。本服按地图限制的规则已从 30 条增至 37 条，包含多对一适配；辅助动作、公共动作和角色分配相互关联，不能相减当作待办数量。祖阿曼 568 和祖尔格拉布 859 已改为大灾变五人本，保留 `cata-za`、`cata-zg`。旧祖尔格拉布另有目标权重逻辑，直接数动作名会漏掉它。
- **范围边界**：同名功能保留实测有效的本服实现，只评估经核实的缺口。AC 缺少对应行为的其他副本、已重做的首领、仅靠传送脱困、强行解除控制、凭空发道具、已删除的抗性技能都不进入本轮。地图有注册仅说明能加载策略。
- **证据边界**。目录统计只核对覆盖范围。优先检查本服缺少的行为，按单个动作核对对象、触发时点、目标、权重和退出条件。后续实测若未复现缺口，不提交修复。

## 团本覆盖与回归

AC 在每张地图的 `*Strategy.cpp` 中注册事件，同目录的动作、触发条件和权重决定具体分工。按目录去除注释，提取 `NextAction`、`TriggerNode` 的字符串首参，并与本服的策略工厂、实际执行函数和通用动作一起比对。遇到缩写或拼写差异按地图号和首领脚本配对。下表数字是 AC 每个目录内去重的动作名数，用于复核扫描范围。按地图分组，同一个动作跨图会计多次。

| 年代 | AC 团本目录与动作名数 | 本服优先回归的现有机制 |
|---|---|---|
| 经典旧世 | MC 20、BWL 23、Aq20 1、Aq40 80 | 活体炸弹、地狱火、沙斯拉尔奥爆、熔岩喷溅后撤、燃烧刺激、三龙侧移、护卫双坦分离、水晶、沙尔图拉旋风 |
| 燃烧的远征 | Kara 54、Gruul 16、Mag 12、Hyjal 37、SSC 69、TK 41、BT 80、SWP 96 | 埃兰火圈与奥爆、格鲁尔碎裂与落石、玛瑟里顿落石、安纳塞隆地狱火避让、卡兹洛加印记低蓝离群、静电、奥术师炸弹、血沸正面避让、毒气新星 |
| 巫妖王之怒 | Ony 7、Naxx 26、Uld 69、OS 7、EoE 4、VoA 6、ICC 55、RS 29 | 侧翼、换坦、躲过载、裂隙、二阶段选敌、超载标记、席瓦娜拔矛、极寒撤离、正面避让 |
| 本服重制五人本 | ZA 29、ZG 0 | 568、859 分别走本服重制策略，旧动作与目标权重都要隔离 |

**如何复核**　用编号查下文对应场景。取 AC 注册到的完整行为及它依赖的权重控制，按本服的地图、难度与实体编号定位，执行前重新检查目标。触发、执行、退出任一步依赖未确认的机制，或需要依靠传送、改状态、直接发物品才能成立，整项暂缓。

## 五人副本 · 骑战与宠物控制

### 玛拉顿（349 · Mara）

- [ ] **MARA-01 毒云中持续约束宠物**。玩家用猎人或术士机器人带宠拉怪，令目标留在毒云、离开后短时重入，再安全拉出。AC `MaraActions.cpp` 的 `MaraudonSetPetStanceAction` 和 `maraudon pet hold since` 保存危险时段；[本服](modules/mod_playerbots/src/strategy/dungeons/Mara/MaraActions.cpp#L82) 对主宠物间隔召回。先测现有召回能否稳定阻止宠物重返毒区。仅在复现后补持续约束与恢复时机：危险期不重复冲回，边缘不来回切换，安全后恢复原指令。远程宠物在安全距离可继续输出，换宠、出本、重登均保留原反应模式。避免把临时被动写入宠物存档。

### 其他五人本的回归边界

下表用于验证通用机制变动。其余 20 个副本的动作和触发器均已有对应入口，只有实际复现差异且能对照 AC 时才把该行拆成开发目标。塞泰克大厅的五处动作改名仍由同类职责执行。

| 副本 · 地图 · AC 目录 | 需要保持的玩家可见结果 |
|---|---|
| 地狱火城墙 543 · Ramp | 奥摩尔诅咒点名者离开队友，纳杉落地后坦克接怪。 |
| 幽暗沼泽 546 · UB | 离开腐臭孢子和孢子云，沼泽蝙蝠准备鞭笞时退出其攻击范围，坦克保住目标。 |
| 奥金尼地穴 558 · AC | 希尔拉克聚焦火焰时离开落点，结束后远程恢复输出。 |
| 塞泰克大厅 556 · Seth | 先打魅惑图腾，艾吉斯施放奥爆时绕柱遮挡，结束后重新取得视线。 |
| 能源舰 554 · Mech | 躲开灵师的追击火焰与火焰路径，非追击者继续打首领。 |
| 魔导师平台 585 · MgT | 切水晶、打断治疗、躲开烈焰风暴，重力失效结束后重新选敌。 |
| 乌特加德城堡 574 · UK | 集火冰墓、躲开因格瓦尔重击，技能结束后回位。 |
| 魔枢 576 · Nex | 优先处理混乱裂隙，克莉斯塔萨战中移动消除严寒。 |
| 艾卓-尼鲁布 601 · AN | 解蛛网缠绕、躲开猛击，目标死亡后恢复输出。 |
| 安卡赫特：古代王国 619 · AK | 优先处理守护者与志愿者，躲开暗影冲击。 |
| 达克萨隆要塞 600 · DTK | 避开尸爆与奥术力场，变身阶段只用实际可用的技能。 |
| 古达克 604 · GD | 破蛇缠绕，躲开毒性新星和旋风斩。 |
| 紫罗兰监狱 608 · VH | 对应首领出现后处理水珠、虚空斥候，转波时清空旧目标。 |
| 岩石大厅 599 · HoS | 粉碎前分散，躲开闪电环。 |
| 闪电大厅 602 · HoL | 艾欧纳尔战中静电过载者离群。洛肯读闪电新星时撤离，施法结束后重新集合。 |
| 净化斯坦索姆 595 · CoS | 躲开食尸鬼爆炸，时光领主埃博克战按队形集合。 |
| 魔环 578 · OC | 能正常上下龙，避开不稳定的球体及奥爆，落地后退出载具动作。 |
| 乌特加德之巅 575 · UP | 避开冰冻之云和斯卡迪的旋风斩，伊米隆激活灾祸时停止攻击，效果结束后恢复。 |
| 灵魂洪炉 632 · FoS | 转火腐化灵魂碎片，灵魂吞噬者战正常切换阶段。 |
| 萨隆矿坑 658 · PoS | 伊克与科勒克、泰兰努斯分别触发自己的机制，脱战后恢复。 |

## 团本复核 · 冰冠堡垒、红玉圣殿与纳克萨玛斯

先让队伍在被控、被点名、临时换目标时能继续打。默认保留真人指定的坦克、集火标记和机器人配置。下文同一地图的目标共用一个注册入口，按机制分别测试。AC 首领文件在对应的 `*Strategy.cpp`、`*Triggers.cpp`、`*Actions*.cpp` 中，可用表内英文或 ID 定位。

### 冰冠堡垒（631 · [ICC](https://github.com/mod-playerbots/mod-playerbots/tree/43b4ac64/src/Ai/Raid/ICC)）

本服已有辛达苟萨严寒躲避。冰冠堡垒本轮只列入 ICC-02 的拔矛救人。

| 目标 | AC 动作与本服触发依据 | 玩家如何验收 |
|---|---|---|
| ☐ ICC-01 玛洛加尔领主救人 | `ICCActions_LM.cpp:IccSpikeAction`；`boss_lord_marrowgar.cpp` 的 36619、38711、38712 和穿刺 69065 | 让队友中骨刺，空闲输出先打活骨刺，坦克保住首领，骨刺死亡后队友解除穿刺、输出回首领。双骨刺时不漏第二根；无人被困时不空转。 |
| ☐ ICC-02 女武神席瓦娜拔矛 | [AC 触发](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/ICC/ICCTriggers.cpp#L633)和[解救动作](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/ICC/Action/ICCActions_SS.cpp#L17)。[席瓦娜 37126](src/server/scripts/Northrend/IcecrownCitadel/icecrown_citadel.cpp#L1104)使队友中 71443 并生成 38248。[正常点击](src/server/game/Entities/Unit/Unit.cpp#L18364)施放 71462，[解救脚本](src/server/scripts/Northrend/IcecrownCitadel/icecrown_citadel.cpp#L2257)解除载具基座的 71443 并移除矛。 | 在 100 码内找矛，进入交互距离后重新确认同团、自己未中 71443、矛仍在受困者身上，停步点击。记录受困者光环消失、矛消失并能再次行动。另测真人抢先救援、两名机器人并发、被困者本人无法自救。 |
| ☐ ICC-03 踏梦者瓦莉瑟瑞娅 | `ICCTriggers.cpp:IccValithriaHealTrigger`、`icc valithria heal`；36789 的 `HealReceived` | 让一名治疗机器人实际抬升绿龙血量；队友濒死时能停下救人，安全后继续。核实满血结算，排除同名非战斗单位及脚本免疫的百分比治疗。只做地面正常施法，不调用 AC 的传送和改速。 |
| ☐ ICC-04 鲜血王子议会 | `ICCActions_BPC.cpp:IccBpcKineticBombAction`；动能炸弹 38454、击飞 72087 | 低空炸弹出现，远程输出先打高度最低的可命中目标，用命中回执和高度回升验收。测试两枚同时存在、超出射程和消失后释放目标，治疗、主坦不接任务。只允许正常移动。 |
| ☐ ICC-05 普崔塞德教授换坦 | `ICCActions_PP.cpp:IccPutricideMutatedPlagueAction`；`boss_professor_putricide.cpp` 第三阶段 72451 | 主坦层数高、副坦层数低时只由指定副坦嘲讽教授，切换成功后不抢回。相同层数、非第三阶段、无可用嘲讽时不误嘲。复用本服按职业选择嘲讽的逻辑，覆盖武僧。 |
| ☐ ICC-06 辛达苟萨施法控制 | [AC 普通难度动作](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/ICC/Action/ICCActions_SG.cpp#L817)在 6 层时返回成功，[另有英雄难度权重](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/ICC/ICCMultipliers.cpp#L827)。 | 对照 69762、69766 的 5 层和 6 层，记录下一次实际施法与层数。普通难度暂停施法的效果待确认，不能由动作返回值推断。 |
| ☐ ICC-07 萨鲁法尔血兽 | [AC 的 icc adds dbs](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/ICC/Action/ICCActions_DBS.cpp#L336)由近战更新骷髅标记，优先存活的血兽，清完回首领。 | 分别记录标记者、远程实际目标、真人改标和最后一只死亡后的行为。远程转火与风筝需要另查依据。 |
| ☐ ICC-08 腐面与烂肠 | `icc rotface move away from explosion`、`icc festergut spore`；不稳定软泥爆炸、毒气孢子 69278 | 分两场测。腐面爆炸锁定落点后正常跑开，不额外添加加速光环；烂肠孢子分别覆盖近战和远程，两组都获得接种后恢复分散。 |
| ☐ ICC-09 教授转火 | `icc putricide volatile ooze`、`icc putricide gas cloud`；37697、37562、气体膨胀 70672 | 绿软锁人时输出帮忙分担，橙软点名者拉开且其他输出转火。只用正常攻击，两种软泥消失后回首领，治疗不追怪，主坦不被副目标拖走。 |
| ☐ ICC-10 鲜血女王与冰霜信标 | `icc bql pact of darkfallen`、`icc sindragosa frost beacon`；71340、70126 | 分两场测。契约只让连线者靠拢解除；冰霜信标点名者分开落冰墓，队友不靠近落点。光环移除后清除临时站位。 |
| ☐ ICC-11 巫妖王 | `icc lich king necrotic plague`、`icc lich king shadow trap`；`boss_the_lich_king.cpp` 的 70337 | 普通模式带瘟疫者接近可传染小怪，安全后驱散，记录跳转目标。无小怪时避免跑入人群。英雄模式单测暗影陷阱，普通模式不等待英雄事件。 |

ICC-02 的世界库依据为 `npc_spellclick_spells` 中 38248 → 71462（`cast_flags=1`、`user_type=2`），以及 `conditions` 里 18 / 38248 / 71462 排除带 71443 的点击者。AC 的[投矛破盾](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/ICC/Action/ICCActions_SS.cpp#L43)是另一项动作。71462 的效果 1 产生 50307，物品使用法术 71466 的基础射程 25 码，AC 的触发器以 30 码为界。须另验物品入包、合法射程及 71463 消失，拔矛通过不计为破盾通过。

### 红玉圣殿（724 · RS）

- [ ] **RS-01 巴尔萨鲁斯**。本体 39751 和镜像 39899 都施放 40504。[本服顺劈](src/server/game/Spells/Spell.cpp#L2127)在主目标附近 5 码搜索额外目标并检查施法者正面半圆。AC [走位](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/RS/Action/RSActions_BAL.cpp#L343)同时考虑多只怪，且受更高优先级的[衰弱烙印限制](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/RS/RSMultipliers.cpp#L59)。先核实 74502 点名、分身交叠和安全落点，不能复用三龙吐息的单一角度判断。
- [ ] **RS-02 萨维亚娜**。`RSActions_SAV.cpp:RsSavianaConflagrationAction`。让多名机器人中 74453，分别离开队伍并选不同落点，未点名者不跟跑；点燃结束后重新站位。保留已实现的正面避让。
- [ ] **RS-03 扎里斯里安**。`RSActions_ZAR.cpp`。对照 `boss_general_zarithrian.cpp` 的 39814 和破甲 74367。有标记权者保留仍存活的唤焰者标记，无有效标记时优先标记首领 20 码内活着的唤焰者，输出转火，清完回首领；单独测当前坦克 4 层与 5 层时副坦接手的差异。真人标记优先。
- [ ] **RS-04 海里昂**。`rs halion meteor`、`rs halion cutter`。物质界 74637 锁定落点后离开危险区，暮光界按光球连线的旋转方向通过安全侧。两界各保留一次未受威胁的对照，换界后清空旧目标。点名光环 74562、74792 按正常规则处理，排除直接删除光环的分支。

### 纳克萨玛斯（533 · Naxx）

- [ ] **NAX-01 格拉斯**。`NaxxActions_Gluth.cpp`。主坦和接手坦继续用已有致死伤换坦；第三坦可用时接手僵尸 16360，猎人按职责减速。残杀 28374 后输出转火低血僵尸，验证其没有进入首领 7 码吞噬范围，清完回首领。补测只有两坦时由猎人协助控场，主副坦不丢首领。
- [ ] **NAX-02 格罗布鲁斯**。`NaxxStrategy.cpp` 的 `mutating injection melee`、`mutating injection ranged`、`rotate grobbulus`。中 28169 的近战拉开，远程到首领背后安全区，排毒后回位；坦克随毒云 28240 出现带位。观察第二次注射出现时，未中注射者不被带入毒区。
- [ ] **NAX-03 塔迪乌斯**。`thaddius move polarity`。极性转换 28089 后同极集合、异极分开；极性不变的成员留位，转换方向改变时重新分配，无电荷者不占用任一组位置。
- [ ] **NAX-04 萨菲隆**。`sapphiron flight position`。升空后用本服冰箭 28522 生成的冰块挡住冰霜吐息 29318，落地后恢复攻击。无可用冰块时不能穿墙或把冰冻角色当普通敌人。
- [ ] **NAX-05 洛欧塞布**。`loatheb choose target`。让孢子从远处接近机器人，比较 1 码内与 1 码外的目标。只在贴近时打孢子，孢子死亡后回首领，记录附近队友获得的增益，避免整团追向远端目标。
- [ ] **NAX-06 克尔苏加德**。`kel'thuzad choose target`。第一阶段同时出现士兵、女妖和憎恶时，按远程分工优先截击士兵或女妖，近战处理逼近的憎恶，首领可打后恢复选敌。没有该职责对应小怪时验证后备目标。

## 团本复核 · 经典旧世与燃烧的远征

### 奥妮克希亚的巢穴（249 · Ony）

- [ ] **ONY-01 飞行阶段**。参考 `ony kill whelps`、`ony avoid eggs move`、`ony move to safe zone`。首领 10184 升空后让副坦接幼龙、输出清幼龙；深呼吸按本服这次飞行方向选安全侧。实测两种方向，移动路线不引爆旁侧的蛋。落地后主坦先接怪再恢复输出，已有地面侧翼动作继续生效。

### 熔火之心（409 · MC）

保留现有 `mc shazzrah move away`。回归远程在 12264 进入 26 码后拉开，安全距离外停止选路，并回归迦顿男爵离群及地狱火躲避。
- [ ] **MC-01a 古雷曼格熔岩喷溅**。本服 [11988](src/server/scripts/EasternKingdoms/BlackrockMountain/MoltenCore/boss_golemagg.cpp#L68)施加 13879，触发 13880（持续 30 秒，上限 50 层）。按 [AC 触发器](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/MC/MCTriggers.cpp#L46)，首领生命值大于 10%、非坦克、至少 20 层且不足 12 码时，[停施法并后撤](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/MC/MCActions.cpp#L115)。[权重控制](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/MC/MCMultipliers.cpp#L128)须同时生效，防止高层重新贴身和远程缺蓝改用肉搏。核对 19/20 层、12 码内外及首领生命值 10% 两侧。验证坦克继续承伤，减益消退或进入最后 10% 时恢复输出。
- [ ] **MC-01 其余分工**。`mc golemagg main tank attack golemagg`、`mc golemagg assist tank attack core rager` 的拉位、熔火怒犬隔离和跨两侧治疗距离仍需单独验证。
- [ ] **MC-02 管理者埃克索图斯**。`MCTriggers.cpp:McMajordomoDamageShieldTrigger`、`MCMultipliers.cpp:MajordomoReflectionMultiplier`。本服 `boss_majordomo_executus.cpp` 的随从获得 21075 时非坦停肉搏，20619 时暂停会被反射的法术，坦克保住随从。两种盾各测一次，未受影响的攻击和治疗继续，盾消失后恢复。

### 黑翼之巢（469 · BWL）

- [ ] **BWL-01 三龙暗影烈焰**。[费尔默 11983](src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/boss_firemaw.cpp#L69)、[埃博诺克 14601](src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/boss_ebonroc.cpp#L69)、[弗莱格尔 11981](src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/boss_flamegor.cpp#L79)均对当前目标施放 22539。DBC 为正面锥形，夹角 82°、半径 45 码。按 [AC 触发](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/BWL/BWLTriggers.cpp#L75)和[动作](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/BWL/BWLActions.cpp#L282)，除当前承伤者外，处于正面左右各 45° 的机器人向较近的安全侧移动，不驱赶背后队员。按首领实际朝向计算，不能直接套用本服按当前攻击目标和固定坐标轴计算的 [RearFlankAction](modules/mod_playerbots/src/strategy/actions/MovementActions.cpp#L2383)。三条龙分场验收，记录近战、远程、治疗在正面和侧后方的轨迹与实际命中，换坦或转向后重算。
- [ ] **BWL-02 埃博诺克换坦**。AC [接手条件](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/BWL/BWLTriggers.cpp#L85)与[防止原坦嘲回](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/BWL/BWLMultipliers.cpp#L94)须成对验证。23340 持续 8 秒。本服 [IsTauntAction](modules/mod_playerbots/src/Utils/EncounterHelpers.cpp#L562)没有武僧分支，`taunt spell` 并非五个坦克职业通用入口。先证实两个坦克均可接手、带光环者不会抢回仇恨。
- [ ] **BWL-03 死爪龙人护卫双坦分离**。[AC 动作](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/BWL/BWLActions.cpp#L310)要求自己正在扛一只 12460，且[仇恨列表](modules/mod_playerbots/src/strategy/actions/TellTargetAction.cpp#L48)中另一只由别的坦克承伤。世界库 469 有 7 个 12460 刷点，SmartAI 使用 24375 战争践踏，半径 15 码。距对方护卫不足 16 码时只退差额，保留[现有远程规则](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L979)。测双坦分拉、同坦拉两只、只有一只、另一只转向非坦和已到 16 码。核对双方仍持有各自目标，未重复拉远。

### 安其拉废墟（509 · Aq20）

AC 只有 `aq20 use crystal`。本服已有 `UseCrystal`。回归 15339 战斗中只由指定交互者使用有效水晶，出现新水晶后放弃旧对象。保留本服刷新脚本。

### 安其拉神殿（531 · Aq40）

- [ ] **AQ40-01 预言者斯克拉姆**。AC `the prophet skeram crowd control mind controlled`。785 控制队友时，分配有可用技能的角色控制，其他输出停止攻击该队友；解除后恢复原职责。复测分身同时在场时不串目标。
- [ ] **AQ40-02 虫群与顽强的范克瑞斯**。按 `bug trio move away from poison cloud`、`fankriss the unyielding swap tanks`、`fankriss the unyielding tanks pick up spawns`。第一战毒云出现后离开危险区；第二战按 28467 层数换坦，空闲坦接新生小虫。分开验收，保留沙尔图拉躲旋风斩。
- [ ] **AQ40-03 双子皇帝、克苏恩**。`twin emperors escape blizzard`、`twin emperors move away from exploding bug`、`c'thun assign tentacle killers`。双子传送后先确认本侧可攻击目标并离开暴风雪和爆炸虫；克苏恩战中分配输出先杀可达的触须，内外场不能互相追逐。两战分开提测。

### 卡拉赞（532 · Kara）

- [ ] **KARA-01 歌剧院大灰狼**。`KaraActions.cpp:BigBadWolfRedHoodRunAwayAction`。17521 用 30768 追人时，红帽机器人沿可达路线绕开队友，其他人不跟着追进狼的正面。连续点两人，追逐结束恢复正常输出。其他歌剧事件绝不触发。
- [ ] **KARA-02 馆长、邪蹄**。`the curator mark astral flare`、`terestian illhoof mark target`。分别验证输出转火新生星界耀斑，以及牺牲队友时先清有效恶魔之链。目标已死亡、消失或真人已标记时不抢标。馆长唤醒阶段回首领。
- [ ] **KARA-03a 埃兰之影奥爆**。[16524](src/server/scripts/EasternKingdoms/Karazhan/boss_shade_of_aran.cpp#L372)依次使用 29967、32265 拉人、30035 减速、29973 奥爆。按 [AC 触发器](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Kara/KaraTriggers.cpp#L236)只在实际施放 29973 且可移动时撤离，基础读条 10 秒、伤害半径 21 码。[AC 动作](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Kara/KaraActions.cpp#L783)撤至 22 码。本服的[范围判定](src/server/game/Entities/Object/Object.cpp#L1727)计入被命中者战斗半径，故在 22 码上加自身战斗半径。若碰撞检测把终点截在伤害范围内，继续检查相邻方向。已有路线能出圈时保留原路线。贴在首领中心 1 码内时按 GUID 分 16 个方向，检查碰撞。[移动限制](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Kara/KaraMultipliers.cpp#L337)持续至读条结束或中断。实测重合、近战、已在圈外、受控、火圈禁移，保留[本服火圈保护](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L616)，不靠瞬移脱险。
- [ ] **KARA-03 其余机制**。`shade of aran mark elemental`、`nightbane ranged move from charred earth`、`nightbane stack away from rain of bones` 分开核对。埃兰转火水元素，夜之魇躲焦土 30129、骨雨 37098 结束后处理骷髅，落地让坦克先接。

### 格鲁尔的巢穴（565 · Gruul）

- [ ] **GRU-01 莫加尔议会**。`high king maulgar mage tank attack krosh`、`high king maulgar assign dps priority`、`high king maulgar command pet target`。玩家分配各坦的目标，输出和宠物同时转火指定议员，克洛什由有对应法术的法师按需接手。缺法师、有真人坦克、指定目标已死时不强制错误换职。保留现有躲旋风和远离克洛什。
- [ ] **GRU-02 格鲁尔落石**。[19044 施放 36240](src/server/scripts/Outland/GruulsLair/boss_gruul.cpp#L219)，[核心生成动态物件](src/server/game/Spells/SpellEffects.cpp#L2009)，半径 8 码、持续 15 秒。按 [AC 取点](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Gruul/GruulValueContext.h#L16)和[距离常量](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Gruul/GruulHelpers.h#L135)，用[本服查询](modules/mod_playerbots/src/Utils/EncounterHelpers.cpp#L414)只搜索本场 17 码内的落点，缓存 100 毫秒。非当前承伤者距最近落点不足 10 码时[撤离](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Gruul/GruulActions.cpp#L469)，15 码内[防止普通移动折返](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Gruul/GruulMultipliers.cpp#L185)，保留坦克接怪、攻击和碎裂避险。以 33525、39187 和石化 33652 分阶段核对。实测两个落点重叠、落石与碎裂同时发生、移速为零、危险消失后恢复跟随。

### 玛瑟里顿的巢穴（544 · Mag）

- [ ] **MAG-01 导魔者**。`magtheridon attack and mark channelers`。按坦克人数分配本地五名导魔者 17256，输出优先打同一标记，治疗照看两侧，导魔者死亡后切下一个。真人指定目标优先，释放首领时清除旧标记。
- [ ] **MAG-02 点击魔盒**。`MagActions.cpp:MagtheridonUseManticronCubeAction`。本服 181713 共五个，`CLICKERS_COUNT=5`。30616 读条前分配五名有资格的队员一人一盒；用正常交互拿到 30410，记录打断与 44032。下一轮改派未疲惫者；阵亡、别人先点、可用人少于五名均能释放预占，不伪造成功。先验普通点击与服务端引导，再接多人分配。

### 海加尔山之战（534 · Hyjal）

- [ ] **HYJ-01a 安纳塞隆地狱火落点**。[17808 对随机玩家施放 31299](src/server/scripts/Kalimdor/CavernsOfTime/BattleForMountHyjal/boss_anetheron.cpp#L162)，基础读条 3.5 秒，召出 17818，[落地 31302](src/server/scripts/Kalimdor/CavernsOfTime/BattleForMountHyjal/boss_anetheron.cpp#L199)影响 10 码。[读取本次施法目标](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Hyjal/Util/HyjalHelpers.cpp#L358)，[按 AC 排除当前承伤者与点名者](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Hyjal/HyjalTriggers.cpp#L98)，不足 12 码的旁人[撤离](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Hyjal/HyjalActions.cpp#L234)。核对点名者移动、施法打断、远处队友和下次换人，记录 31302 命中与恢复行动，不能追着旧目标跑。
- [ ] **HYJ-01 其余机制**。`rage winterchill ranged get out of death and decay` 与 `anetheron bring infernal to infernal tank` 待验证。分别测寒冬死亡凋零和地狱火落地后的副坦交接、转火与回位。
- [ ] **HYJ-02 阿兹加洛尔**。`azgalor ranged get out of rain of fire`、`azgalor move to doomguard tank`。31340 火雨按可达路径撤离；31347 末日点名靠近副坦交接位置，新生末日守卫有坦克接手。提前死亡、团灭重开后旧位置失效。保留卡兹洛加已有低蓝规则。

### 毒蛇神殿（548 · SSC）

- [ ] **SSC-01 盲眼者莱欧瑟拉斯**。`leotheras the blind destroy inner demon`。被点名者攻击属于自己的 21857，其他人不误抢不可伤害的恶魔，内心恶魔消失后重新锁定当前可攻击的首领形态。保留躲旋风斩。
- [ ] **SSC-02 瓦丝琪**。`lady vashj attack tainted elemental`、`lady vashj avoid toxic spores`。第二阶段在射程内优先打污染元素；第三阶段根据剧毒孢子蝠 22140 投下的毒区（触发器 22207、法术 38575）选择安全点。验证远近战不连续踩入第二片毒区，不追空中蝙蝠，不打断已有静电离群。只采用选敌和走位，排除强制落地。

### 风暴要塞（550 · TK）

- [ ] **TK-01 奥与空灵机甲**。`al'ar assist tanks pick up embers`、`al'ar avoid flame patches and dive bombs`、`void reaver avoid arcane orb`。副坦接余烬，本服火焰地带 20602 生成后避开落点；机甲战远程避开 34172 的实际投射落点，不能误跟首领当前目标移动。分两场验证，移动结束可恢复输出。
- [ ] **TK-02 索兰莉安与凯尔萨斯**。`high astromancer solarian target solarium priests`、`kael'thas sunstrider assign legendary weapon dps priority`、`kael'thas sunstrider avoid flame strike`。近战分打两名 18806，远程清完密探后帮打祭司；武器阶段按分工优先击杀有效目标，烈焰风暴 36735 结束前离开落点。分别测试祭司先死一只、武器清完和转阶段。保留已有炸弹离群。

### 黑暗神殿（564 · BT）

- [ ] **BT-01 苏普雷姆斯、阿卡玛之影**。`supremus kite boss`、`supremus move away from fire`、`shade of akama attack channelers and sorcerers`。被追者避开火山 23085 和火线，把首领带离队友，换人追击时立即交接；另一场优先清 23421 等维持放逐的施法者，确认阿卡玛能脱离放逐。
- [ ] **BT-02 莎赫拉丝主母**。[AC 分散](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/BT/BTActions.cpp#L1413)按光环 41001 收集队员。[本服脚本](src/server/scripts/Outland/BlackTemple/boss_mother_shahraz.cpp#L165)记录目标 GUID、施放 40869，随后处理 40871。未证实受影响队员有可供机器人识别的同等持续标记。先记录传送到解散全程，不按瞬时特效猜目标。
- [ ] **BT-03 伊利达雷议会**。`BTActions.cpp:IllidariCouncilInterruptCircleOfHealingAction`。玛兰德 22951 读 41455 时由一名射程内有可用打断的角色处理；首选技能冷却或失去视线时有后备接手，主坦不切走。记录施法中断回执和治疗是否落地。
- [ ] **BT-04 伊利丹**。`illidan stormrage assist tanks handle flames`、`illidan stormrage assign target priority`。两只埃辛诺斯之焰由不同坦克接手，输出跟随有效目标。小怪死亡及转阶段时恢复首领，首领不可选时不重复施法。

### 太阳之井高地（580 · SWP）

- [ ] **SWP-01 布鲁塔卢斯**。`brutallus isolate burn`、`brutallus position ranged in two groups`。燃烧 46394 点名者脱离队伍，其余成员维持两组分摊陨石猛击 45150，坦克按实际承伤切换。一次点名切换后仍有两组，不能全队跟跑。
- [ ] **SWP-02 菲米丝和艾瑞达双子**。`felmyst run away from encapsulated player`、`felmyst avoid demonic vapor`、`eredar twins conflagration target move from group`。菲米丝封装 45661 时周围角色退开，地面毒气新星驱散不回退；双子点燃时仅被点名者离群，回位不踩火。两战分别验收。
- [ ] **SWP-03 穆鲁与基尔加丹**。`m'uru kill dark fiends with dispel`、`kil'jaeden pick up sinister reflection`。能驱散者在黑暗魔接触队伍前驱散，缺少可用技能时让开；副坦接镜像，输出按团队目标击杀，镜像消失后切回首领。

## 团本复核 · 巫妖王之怒其他团本

### 奥杜尔（603 · Uld）

本服已有锋鳞哨兵旋风、布伦迪尔过载、维扎克斯无面者印记。下列场景保留复核。

- [ ] **ULD-01 钢铁议会**。`iron assembly rune of power action`。当前承伤坦在首领获得 61974 后带出能量符文，治疗保持视线。对照符文命中首领和符文远离首领，验证只有前者拉位，符文消失后不继续后退。回归已有过载躲避。
- [ ] **ULD-02 锋鳞**。保留现有哨兵旋风。[AC 躲火](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Uld/UldActions.cpp#L417)依赖 34188、主副坦分工与落地判定。本服 63236 → 63308 召出 34188，[该单位实际施放 64734](src/server/scripts/Northrend/Ulduar/Ulduar/boss_razorscale.cpp#L960)并周期触发 64733。先查被动不可攻击单位能否进入目标列表，回归火区重叠、地面阶段与实际伤害。
- [ ] **ULD-03 霍迪尔**。`hodir move snowpacked icicle`。急速冻结前寻找已落地能提供保护的雪堆。两处雪堆择近且可达者；落冰尚未结束、雪堆消失或已在安全处时不抢跑。观察冻结后队员是否被冰封，治疗能恢复治疗。
- [ ] **ULD-04 弗蕾亚与维扎克斯**。[AC](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/Uld/UldActions.cpp#L1493)按最近的 194902 躲避自然炸弹。[本服](src/server/scripts/Northrend/Ulduar/Ulduar/boss_freya.cpp#L1879)由 34129 生成物件，延迟 8 至 10 秒再激活并施放 64587。先确认爆炸后物件何时退出搜索，避免绕开失效落点。另测暗影冲撞 62660 在途与落地后的差别，保留无面者印记优先级。
- [ ] **ULD-05 米米尔隆**。`mimiron phase 4 mark dps action`。在第四阶段按职责给有效部件分配标记，观察近战与远程的实际伤害对象。某部件暂不可攻击时切到仍可攻击的部件，修复后重新判定；真人改标不抢回，团灭后清空旧 GUID。
- [ ] **ULD-06 尤格萨隆凝视**。`yogg-saron lunatic gaze action`。64163 期间转身背向首领，比较背向与正对时的理智值。读条结束恢复朝向，验证下一次凝视及转阶段仍能重新判定。

### 黑曜石圣殿（615 · OS）

- [ ] **OS-01 火墙**。AC `avoid flame tsunami`。按 30616 实体的移动方向和实际缺口选路。左右来墙各测一次，近战和远程能从可走缺口通过，已有暮光裂隙避让不把机器人推回火墙。墙过后恢复职责。
- [ ] **OS-02 转火**。`sartharion attack priority`。输出只对同相位可攻击单位按沙德隆的信徒、维斯匹隆、塔尼布隆、沙德隆、萨塔里奥的顺序转火。验证无龙、一龙、三龙和已死亡的目标，主坦保持朝向，传送门内外不串目标。保留已有暮光裂隙躲避。

### 永恒之眼（616 · EoE）

- [ ] **EOE-01 第一阶段站位**。`EoEActions.cpp:MalygosPositionAction`。主坦固定首领朝向。没有能量火花 30084 时，除猎人外的非坦成员偏离集合点过远才归队。有火花时不强制集合；测火花出现、消失、转阶段，保留二阶段按职责选择 30249 和 30245。AC 已注释的拉火花逻辑不启用。
**待核实**：第三阶段 `eoe fly drake` 和 `eoe drake attack` 依赖本服红龙座位与技能栏。确认正常登龙、能量消耗、伤害和治疗回执，再决定是否立项。

### 阿尔卡冯的宝库（624 · VoA）

- [ ] **VOA-01 埃玛尔隆超载**。[本服标记](modules/mod_playerbots/src/strategy/raids/ClassicRaidRules.h#L185)已经检查 33998 的 64217。[首领脚本](src/server/scripts/Northrend/VaultOfArchavon/boss_emalon.cpp#L143)调用 `minion->CastSpell(me, SPELL_OVERCHARGED, true)`，该法术的隐式目标是施法者。先核实实际带光环的小怪、机器人是否改标和清怪后是否回标。保留真人标记，未复现前不加第二套标记策略。

## 开发与验收

**记录格式**：`目标编号｜状态｜对照与候选提交｜职业、等级与难度｜本次操作和结果｜证据链接｜剩余问题和下一步`。多首领条目开工时拆成 a、b 等子项，每场独立验收。每个已验证机制独立提交。面向上游的修复从最新 `playerbot` 开独立 fix 分支，一项机制一个 PR。保留默认的策略开关并遵循队长命令。

**每个阶段完成后暂停，由维护者验收通过再进入下一阶段。** 当前只验证表内七项。客户端登录、机器人上线与首领机制验收分开记录。

1. **开始前**，刷新 AC 模块与本服提交号，核对地图工厂、战斗与非战斗引擎、目标排除、动作权重、职业别名、现有通用处理和本服首领脚本。按 5.4.8 的实体编号、实际难度、阶段、载具座位、可见性和光环识别。真实世界库与脚本冲突时先验证场景，再决定是否进入目标。
2. **按副本分开交付**。一个目标只处理一种可独立回归的行为。同一行列出多场的，开工前拆成独立子项，分别保留结果。首领规则只在对应地图、正确战斗、角色职责和有效对象上运行；动作执行前重查条件。对照开关关闭、出本、换图、脱战、灭团重试、真人接手和目标销毁。全局 AI 热循环不得为这些首领逐帧扫描全地图。
3. **通用通过条件**。每项先记录旧版行为，再用相同难度、职责与队伍进行正、反例。开发服用项目无头客户端带指定队友；WoWCli 或 5.4.8 游戏端独立复核玩家看到的目标、移动、技能、光环和首领状态。首领正常触发至少两次，记录动作前后数值、技能命中与返回战斗。单人高等级碾压、GM 强制完成、只看到策略名、模拟对象断言都不能代替实战。方法需要真人客户端才可观察时保留待验项。
4. **性能与兼容**。对照同一机器人配置和在线规模，采集稳定期及拉怪时的世界循环平均、最长帧、异常日志和动作执行次数。出现持续退化、死循环换位、寻路穿墙、账号数据残留或新崩溃时暂停交付。涉及真人决策的自动标记、队长指挥或新开关，保持真人优先；超出 AC 行为的扩展默认关闭。
5. **文档随开发维护**。开工前把当前项展开为玩家操作、职责和观察点。每次修复、复测、同步 AC 或合并上游后一起更新本文。部分通过只留下未过条件及复测入口；完整通过后将提交号、测试环境、操作、结果与可查证记录写入更新日志或对应 PR，在本文删除完成项。每个阶段完成后交维护者验收，通过后再切换阶段。没有 AC 对应、本服脚本不生效或两版机制不同的项移出开发队列并记录原因。

## 暂缓与排除

- 只在完整行为符合本服机制时列入。ICC-03、04、08、09 的治疗、选敌和爆炸预判可以用于比对，不能把去掉传送、加速光环或直接改状态后的部分动作认定为完整移植。

- AC 的 `thorim unbalancing strike action` 直接删除 62130，`hodir biting cold jump` 直接移除减益。米米尔隆火箭和科隆加恩眼棱有传送分支，米米尔隆、维扎克斯和尤格萨隆另有直接改怪物或资源的动作。这些实现都排除，等待有正常机制的参照。

- 祖阿曼和祖尔格拉布按 5.4.8 重做后的五人本处理，不把旧团本的分身、职业和三目标控血套进新实例。安其拉废墟只回归既有水晶动作。本服已有熊猫人策略继续维护，AC 的 3.3.5 模块不能给雷电王座、决战奥格瑞玛提供原版行为依据。
- 车辆、跨相位传送门、灵魂世界和指定物品交接都先查本服通行链。奥杜尔载具与传送、冰冠炮艇与梦境、卡拉赞光柱分配、瓦丝琪传核、凯尔萨斯临时武器等不能仅凭 AC 有动作名就排为可直接移植。
- 通用策略工厂的注册名差集包括 `behind`、`react`、`maintenance`、`worldbuff`。本服已在多个职业注册 `behind`，战斗唤醒另有更新路径。丢弃、分解物品及外部世界增益规则不随副本自动启用。对照 AC 的 10 个共同职业时，不能用注册名差集直接判断缺失。例如[恢复德已有持续治疗策略](modules/mod_playerbots/src/strategy/Classes/druid/HealDruidStrategy.cpp#L146)，生命之树在 5.4.8 有冷却时间，不能照搬旧形态前置条件。[猎人陷阱循环](modules/mod_playerbots/src/strategy/Classes/hunter/HunterTriggers.h#L383)依赖本版不可学的献祭陷阱。
- AC 的[副本钥匙让给真人](https://github.com/mod-playerbots/mod-playerbots/commit/e91754c9)还需要核实本服有效钥匙、轮流拾取和直接拾取的时序。只让机器人放弃拾取不能证明真人能拿到钥匙。
- MC-02 的反射过滤要先核实驱散与引导子法术。[AC 权重](https://github.com/mod-playerbots/mod-playerbots/blob/43b4ac64/src/Ai/Raid/MC/MCMultipliers.cpp#L174)对驱散有例外，[本服反射判定](src/server/game/Spells/Spell.cpp#L656)对正面法术的条件不同。
