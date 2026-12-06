# AGENTS.md

## Python
Python using `py` command.

## Extracting Decompiled C/C++

When extract a C/C++ function from IDA Pro MCP, put output into `./src`.
The extracted function name should have prefixed with `hook_`.
Use the `sbz` namespace.
The extracted function should have clean control flow, 
remove GOTO if possible, better function arguments name, better local variable name,
and explain the steps with comments. The file should save with Shift-JIS encoding.

Add reference to global variables by direct access to its address, for example if the function has access to variable, example:

```c
sbz::CSBZGlobal (&g_SBZGlobal) = *(sbz::CSBZGlobal*)0x880680;
```

For function call other than API call, you might add references to target function address, example:

```c
extern bool(__cdecl* ParseSDTFile_42D4A0)(CSDTScript* pSDTScript, BYTE* lpMem, int nSize) = reinterpret_cast<bool(__cdecl*)(CSDTScript * pSDTScript, BYTE * lpMem, int nSize)>(0x42D4A0);
```

At the top of file should have and not using precompiled header (.pch):

```c
#include "pch.h"
#include "defer.h"

#include <iostream>
#include <type_traits>
#include <fstream>
#include <cinttypes>

#include "console.hpp"
#include "globals.hpp"
#include "util.hpp"

#include "sbz_header.hpp"
#include "sbz_intern.hpp"
#include "struct.hpp"
```

You don'n need to dig deeper to verify by try to compiling it.

## Create IDA Python Script

The script file should be written into `./idascripts` sub folder. The script should compatible with IDA Pro 9.1.
To iterate over function use `idautils.FuncItems(func_ea)` instead.

## Others

