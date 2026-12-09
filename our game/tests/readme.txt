tests\ 目录说明（负责人：D）
=================================================

run_tests.bat             编译并运行全部自测，双击即可
test_main.cpp             自测程序本体（57 项断言）
bin\                      编译产物（tests.exe），不要提交

为什么单独一个程序、不放进 our game.vcxproj？
    一个 C++ 工程只能有一个 main 函数。
    our game.exe 的 main 在 src\main.cpp（菜单启动器），
    测试程序自己也有一个 main，放同一个工程里会链接冲突。
    所以测试用命令行的 cl 单独编译成一个 tests.exe，互不干扰。

它编译哪些文件？
    src\level.cpp  src\replay.cpp  src\editor.cpp  tests\test_main.cpp
    也就是 D 负责的三个模块 + 测试自己。
    如果哪天 A 或 B 的模块也需要测试，把他们的 .cpp 加进 run_tests.bat 那一行即可。

改了代码以后怎么用？
    双击 run_tests.bat -> 看到 "ALL PASSED" 就是绿的。
    看到 [失败] 就照那一行的描述回去改，改完再跑一次。