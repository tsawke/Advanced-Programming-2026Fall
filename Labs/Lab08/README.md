# Lab08

在本目录执行 `bash build.sh`，分别生成第1题的静态库 `exercise1/libswap.a`、第2题的共享库 `exercise2/libmatch.so`，以及三题各自的 `main` 程序。第3题保留讲义给定的 `SALES` 命名空间、`QUATERS` 常量名和函数接口，输入数量为1至4。

```bash
./exercise1/main
LD_LIBRARY_PATH="$PWD/exercise2${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" ./exercise2/main
./exercise3/main
```

在 VS Code 中打开本目录后，按 `Ctrl+Shift+B` 编译；通过“终端 → 运行任务”选择 `Run exercise 1`、`Run exercise 2` 或 `Run exercise 3`。第2题的运行任务会为本次进程设置共享库搜索路径。
