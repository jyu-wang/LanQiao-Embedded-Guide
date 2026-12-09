import { defineConfig } from 'vitepress'

export default defineConfig({
  base: '/LanQiao-Embedded-Guide/',
  lang: 'zh-CN',
  title: '蓝桥杯嵌入式：从零基础到国奖',
  description: '面向零基础选手的 STM32G431 / CT117E-M4 蓝桥杯嵌入式系统实战教材与真题源码库',
  lastUpdated: true,
  cleanUrls: true,
  srcExclude: [
    'node_modules/**',
    'code/past_exams/*/**',
    'code/template/*/**'
  ],
  rewrites: {
    'README.md': 'index.md'
  },
  ignoreDeadLinks: [
    /LICENSE(-CODE)?$/,
    /\/code\/(modules|stages|hal_mock|template|past_exams)\//,
    /^\.\.?\/.*\.(c|h|ioc|uvprojx|s)$/,
    /^\.\/(\.\.\/)?(modules|1[3-7]th-(provincial|national))\/index$/
  ],
  themeConfig: {
    search: {
      provider: 'local'
    },
    nav: [
      { text: '全书目录', link: '/' },
      { text: '环境安装', link: '/01-第一篇-零基础入门/02-开发环境搭建与CubeMX初体验#从零开始安装开发环境' },
      { text: '序章开始', link: '/00-序章/00-蓝桥杯嵌入式到底考什么' },
      { text: '真题源码库', link: '/code/past_exams/README' },
      { text: '起步模板', link: '/code/template/README' },
      { text: '4T 评测网', link: 'https://www.4t.wiki/' }
    ],
    sidebar: [
      {
        text: '序章',
        items: [
          { text: '00 · 蓝桥杯嵌入式到底考什么', link: '/00-序章/00-蓝桥杯嵌入式到底考什么' }
        ]
      },
      {
        text: '第一篇：零基础入门',
        collapsed: false,
        items: [
          { text: '01 · 认识 CT117E-M4 与 G431', link: '/01-第一篇-零基础入门/01-认识CT117E-M4开发板与STM32G431' },
          { text: '02 · 开发环境与 CubeMX 初体验', link: '/01-第一篇-零基础入门/02-开发环境搭建与CubeMX初体验' },
          { text: '03 · 嵌入式必备 C 语言基础', link: '/01-第一篇-零基础入门/03-嵌入式必备C语言基础' },
          { text: '04 · 第一个工程与锁存器 PD2', link: '/01-第一篇-零基础入门/04-第一个工程-点亮LED与理解锁存器PD2' },
          { text: '05 · 建立贯穿全书的基础工程框架', link: '/01-第一篇-零基础入门/05-建立贯穿全书的基础工程框架' }
        ]
      },
      {
        text: '第二篇：外设配置',
        collapsed: true,
        items: [
          { text: '06 · GPIO 输出与 LED 进阶控制', link: '/02-第二篇-外设配置/06-GPIO输出与LED进阶控制' },
          { text: '07 · GPIO 输入与独立按键驱动', link: '/02-第二篇-外设配置/07-GPIO输入与独立按键驱动' },
          { text: '08 · LCD 屏幕显示与防残影技巧', link: '/02-第二篇-外设配置/08-LCD屏幕显示与防残影技巧' },
          { text: '09 · ADC 模拟电压采集 R37/R38', link: '/02-第二篇-外设配置/09-ADC模拟电压采集-R37与R38' },
          { text: '10 · 定时器基础与 PWM 波形输出', link: '/02-第二篇-外设配置/10-定时器基础与PWM波形输出' },
          { text: '11 · 定时器输入捕获与频率测量', link: '/02-第二篇-外设配置/11-定时器输入捕获与频率测量' },
          { text: '12 · 串口 UART 与 DMA 不定长接收', link: '/02-第二篇-外设配置/12-串口UART通信与DMA不定长接收' },
          { text: '13 · I2C 总线与 AT24C02 掉电存储', link: '/02-第二篇-外设配置/13-I2C总线与AT24C02掉电存储' },
          { text: '14 · RTC 实时时钟与时间戳记录', link: '/02-第二篇-外设配置/14-RTC实时时钟与时间戳记录' },
          { text: '15 · 外设综合配置与引脚冲突排查', link: '/02-第二篇-外设配置/15-外设综合配置与引脚冲突排查' }
        ]
      },
      {
        text: '第三篇：逻辑算法',
        collapsed: true,
        items: [
          { text: '16 · 需求拆解与非阻塞时间片轮询', link: '/03-第三篇-逻辑算法/16-需求拆解与非阻塞时间片轮询架构' },
          { text: '17 · 多界面切换与参数编辑回滚', link: '/03-第三篇-逻辑算法/17-多界面切换与参数编辑回滚机制' },
          { text: '18 · 数值映射、平滑渐变与统计', link: '/03-第三篇-逻辑算法/18-数值映射-平滑渐变与统计计算' },
          { text: '19 · 时间窗口类考点完全攻略', link: '/03-第三篇-逻辑算法/19-时间窗口类考点完全攻略' },
          { text: '20 · 有限状态机设计方法', link: '/03-第三篇-逻辑算法/20-有限状态机设计方法' },
          { text: '21 · 串口命令协议解析与校验', link: '/03-第三篇-逻辑算法/21-串口命令协议解析与数据校验' },
          { text: '22 · 数组、结构体与多对象日志', link: '/03-第三篇-逻辑算法/22-数组-结构体与多对象日志管理' }
        ]
      },
      {
        text: '第四篇：赛题实战',
        collapsed: false,
        items: [
          { text: '23 · 实战热身：双模块组合微项目', link: '/04-第四篇-赛题实战/23-实战热身-双模块组合微项目训练' },
          { text: '24 · 第 14 届省赛：ADC 与 PWM 闭环', link: '/04-第四篇-赛题实战/24-省赛实战-第14届ADC与PWM综合闭环' },
          { text: '25 · 第 15 届省赛：双路输入捕获测频', link: '/04-第四篇-赛题实战/25-省赛实战-第15届双路输入捕获测频' },
          { text: '26 · 第 16 届省赛：双路 ADC 与 PWM', link: '/04-第四篇-赛题实战/26-省赛实战-第16届双路ADC与PWM闭环' },
          { text: '27 · 第 17 届省赛：压力流量与 PWM', link: '/04-第四篇-赛题实战/27-省赛实战-第17届压力流量与PWM闭环' },
          { text: '28 · 第 13 届国赛：测频与双路电压记录', link: '/04-第四篇-赛题实战/28-国赛实战-第13届频率测量与双路电压记录' },
          { text: '29 · 第 15 届国赛：串口坐标与路径行进', link: '/04-第四篇-赛题实战/29-国赛实战-第15届串口坐标协议与路径行进' },
          { text: '30 · 第 16 届国赛：密码验证与 PWM 闭环', link: '/04-第四篇-赛题实战/30-国赛实战-第16届密码验证与PWM闭环' },
          { text: '31 · 国赛防乱套方法论与 4h 限时模拟', link: '/04-第四篇-赛题实战/31-国赛防乱套方法论与4小时限时模拟' }
        ]
      },
      {
        text: '第五部分：附录与配套代码',
        collapsed: true,
        items: [
          { text: 'A1 · 硬件引脚与资源冲突速查', link: '/05-附录与速查/A1-硬件引脚与资源冲突速查表' },
          { text: 'A2 · HAL 高频函数与 CubeMX 速查', link: '/05-附录与速查/A2-HAL库高频函数与CubeMX配置速查' },
          { text: 'A3 · 考场代码模板速查库', link: '/05-附录与速查/A3-考场代码模板速查库' },
          { text: 'A4 · 核心算法与状态机模板库', link: '/05-附录与速查/A4-核心算法与状态机模板库' },
          { text: 'A5 · 客观题高频考点与考前速记', link: '/05-附录与速查/A5-客观题高频考点与考前速记' },
          { text: 'A6 · 省赛客观题真题解析（13–16 届）', link: '/05-附录与速查/A6-历届省赛客观题真题解析-13至16届' },
          { text: 'A7 · 考前自查与赛场避坑清单', link: '/05-附录与速查/A7-考前自查与赛场避坑终极清单' },
          { text: 'A8 · 真题考点矩阵与 v1 映射表', link: '/05-附录与速查/A8-真题考点覆盖矩阵与v1笔记映射表' },
          { text: 'code/ · 统一工程模块与阶段示例', link: '/code/README' },
          { text: 'code/template/ · 起步模板工程', link: '/code/template/README' },
          { text: 'code/past_exams/ · 7 套真题完整工程', link: '/code/past_exams/README' },
          { text: 'CONTRIBUTING · 参与贡献指南', link: '/CONTRIBUTING' }
        ]
      }
    ],
    socialLinks: [
      { icon: 'github', link: 'https://github.com/jyu-wang/LanQiao-Embedded-Guide' }
    ],
    outline: {
      level: [2, 3],
      label: '本页目录'
    },
    docFooter: {
      prev: '上一页',
      next: '下一页'
    },
    footer: {
      message: '教材正文采用 CC BY 4.0，原创工程代码采用 MIT License',
      copyright: 'Jingyu Wang · LanQiao-Embedded-Guide'
    }
  }
})
