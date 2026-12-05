# 参与贡献指南

欢迎为 **《蓝桥杯嵌入式：从零基础到国奖》**（`LanQiao-Embedded-Guide`）提交勘误、代码改进或补充历届真题解法。在发起 Issue 或 Pull Request 前，请先阅读以下约定：

---

## 一、你可以贡献什么

1. **勘误与细节修正**：指出教材章节中存在的引脚标号、寄存器/HAL 用法、逻辑边界错误或笔误。
2. **补充真题题解与参考工程**：例如补齐 **第 14 届国赛** 或其他年份省/国赛的实战工程源码与解题拆解。
3. **跨平台 / 编译器兼容改进**：在不破坏教材逻辑与 CT117E-M4 兼容性前提下优化模块化代码（`code/modules/`、`code/stages/`）。

---

## 二、版权与隐私红线（提交 PR 必读）

- **严禁上传蓝桥杯官方竞赛试题 PDF 原卷、官方数据包闭源下载包或他人未授权收费资料**。题解章节只保留原创总结的功能摘要、个人代码与解题分析，引导读者前往 [蓝桥杯大赛官网](https://dasai.lanqiao.cn/) 或 [4T 评测网（四梯评测网）](https://www.4t.wiki/) 获取原卷与自动测评。
- **工程源码请做轻量化裁剪**：仅保留 `*.ioc`、`Core/`、`MDK-ARM/*.uvprojx` 与启动文件；不要提交 `Drivers/`、`.mxproject`、Keil 编译缓存（`Objects/`、`Listings/`、`*.axf`、`*.hex`、`*.uvguix.*`）或包含本机 Windows/macOS 绝对路径与个人隐私的配置文件。
- **文件编码规范**：所有文本、Markdown 与 C/H 源码请统一使用 **UTF-8（无 BOM）** 保存，避免在 GitHub 与 Obsidian 出现中文乱码。

---

## 三、本地提交流程建议

1. Fork 本仓库并从 `main` 新建功能分支（如 `docs/fix-ch27` 或 `feat/14th-national`）。
2. 修改 Markdown 时：
   - 请使用 GitHub 与 Obsidian 同时兼容的**标准相对路径链接**（如 `[第 27 章](./04-第四篇-赛题实战/27-省赛实战-第17届压力流量与PWM闭环.md)`），不要使用 Obsidian 专有 `[[WikiLink]]`。
   - 修改 `code/modules/` 或 `code/stages/` 后，建议运行 `clang -std=c99 -Wall -Wextra -Werror -fsyntax-only -I code/hal_mock -I code/modules code/modules/*.c code/stages/*.c` 做基础语法回归。
   - 如已安装 Node.js，可运行 `npm ci && npm run docs:build` 检查 VitePress 在线站是否存在坏链或构建报错。
3. 在 PR 描述中如实说明你修改了哪些章节、是否在实体 CT117E-M4 开发板上烧录实测过。

---

## 四、交流与提问

如果你在备赛练习或使用工程模板时遇到问题，优先前往本仓库的 [GitHub Discussions](https://github.com/jyu-wang/LanQiao-Embedded-Guide/discussions) 发起讨论，常见好问题后续会沉淀进附录 A7。
