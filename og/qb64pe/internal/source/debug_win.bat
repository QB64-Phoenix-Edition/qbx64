@echo off
cd %0\..\
cd ../..
echo C++ Debugging: qb64pe.exe using lldb.exe
echo Debugger commands:
echo After the debugger launches type 'run' to start your program
echo After your program crashes type 'list' to find where the problem is and fix/report it
echo Type 'quit' to exit
echo (the LLDB debugger has many other useful commands, this advice is for beginners)
pause
internal\c\c_compiler\bin\lldb.exe "qb64pe.exe"
pause
