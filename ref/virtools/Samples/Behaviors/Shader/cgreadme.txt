Notes about the CG Shader configuration :
=========================================

Before compiling the project in either of the Win32 Debug/Release CGfx configuration, you must :

- install CG Toolkit (the actual implementation is compiled with the 1.2 release yet)

- define the environement variables CG_BIN_PATH, CG_INC_PATH, CG_LIB_PATH
	
		For information here is how they are on my station :

		CG_BIN_PATH = C:\Program Files\NVIDIA Corporation\Cg\bin
		CG_INC_PATH	= C:\Program Files\NVIDIA Corporation\Cg\include
		CG_LIB_PATH	= C:\Program Files\NVIDIA Corporation\Cg\lib

		it should be the same if you did a standard installation (ie. not changing the target dirs)

- Additionally you must copy the dlls from $(CG_BIN_PATH) to the dev.exe location, future release may include
  them as well in the package (but it would therefore include some issues for upgrading to new versions of CG)