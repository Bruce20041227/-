project 文件包含了全套代码
注意可能会由于目录命名“傅承阳”有中文导致错误，project要是出问题可以单独拿出来，最好都试一下
其中的文件结构：

```
project/
├── sm2_sig/           # SM2数字签名系统
├── OT/                # 1-out-of-2 OT 协议系统
├── sm4.c              # 单独SM4测试程序
```

SM2数字签名子项目结构

```
sm2_sig/
├── makefile
├── README.md
├── docs/             # 待签名、验签文档、公私钥等
├── include/          # bn.h, EC.h, random.h, sm2.h, sm2_file.h
├── output/           # 编译的可执行文件
└── src/              # bn.c, EC.c, random.c, sm3.c, sm2.c, sm2_file.c, test_sm2.c, main.c, sm2_ui.c
```

OT协议子项目结构

```
OT/
├── makefile
├── README.md
├── docs/
├── include/          # bn.h, EC.h, random.h, ot.h
├── output/           # 编译的可执行文件
└── src/              # bn.c, EC.c, random.c, sm3.c, sm4.c, ot.c, ot_tests.c, main_ot.c, ot_gui.c
```


另外
report 文件包含报告的markdown文件和pdf,还有报告中的用图
如果老师觉得pdf图片太小可以在这里看