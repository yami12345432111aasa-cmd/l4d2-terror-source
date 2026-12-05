rem script to update libcef from Steam/main to this project
rem brings over all the dll's and import libraries and support libraries plus updates the header files
rem run this, then resolve the changelist in perforce and submit
SET SRCDIR=//Steam/main
SET DSTDIR=//console/l4d2
p4 merge %SRCDIR%/client/ubuntu12_32/libcef.so %DSTDIR%/src/lib/linux32/release/libcef.so
p4 merge %SRCDIR%/client/ubuntu12_32/libcef.so %DSTDIR%/game/bin/libcef.so
p4 merge %SRCDIR%/src/lib/ubuntu12_32/release/libcef_dll_wrapper.a %DSTDIR%/src/lib/linux32/release/libcef_dll_wrapper.a

p4 merge %SRCDIR%/client/osx32/libcef.dylib %DSTDIR%/src/lib/osx32/release/libcef.dylib
p4 merge %SRCDIR%/client/osx32/libcef.dylib %DSTDIR%/game/bin/libcef.dylib
p4 merge %SRCDIR%/src/lib/osx32/release/libcef_dll_wrapper.a %DSTDIR%/src/lib/osx32/release/libcef_dll_wrapper.a
p4 merge $SRCDIR/client/osx32/libcef.dylib.dSYM/...  $DSTDIR/game/bin/libcef.dylib.dSYM/...

p4 merge %SRCDIR%/src/lib/win32/release/libcef.lib %DSTDIR%/src/lib/win32/release/vs2010/libcef.lib
p4 merge %SRCDIR%/src/lib/win32/release/libcef_dll_wrapper.lib %DSTDIR%/src/lib/win32/release/vs2010/libcef_dll_wrapper.lib
p4 merge %SRCDIR%/client/bin/libcef.dll %DSTDIR%/game/bin/libcef.dll
p4 merge %SRCDIR%/client/bin/libcef.pdb %DSTDIR%/game/bin/libcef.pdb

p4 merge %SRCDIR%/client/bin/icudt.dll %DSTDIR%/game/bin/icudt.dll


p4 merge %SRCDIR%/src/external/cef/include/... %DSTDIR%/src/thirdparty/cef/include/...
