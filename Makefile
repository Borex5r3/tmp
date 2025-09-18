# Compiler
CXX = cl
CXXFLAGS = /nologo /EHsc /std:c++17 /W4 /WX /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /DNTDDI_VERSION=0x0A000007


# Tinky sources
TINKY_DIR = tinky
TINKY_SRC = $(TINKY_DIR)\src\svc.cpp $(TINKY_DIR)\src\ServiceManager.cpp $(TINKY_DIR)\src\ServiceRuntime.cpp $(TINKY_DIR)\src\Utils.cpp $(TINKY_DIR)\src\svc_updater.cpp
TINKY_OBJS = $(TINKY_DIR)\src\svc.obj $(TINKY_DIR)\src\ServiceManager.obj $(TINKY_DIR)\src\ServiceRuntime.obj $(TINKY_DIR)\src\Utils.obj $(TINKY_DIR)\src\svc_updater.obj
TINKY_EXES = svc.exe svc_updater.exe

# Winkey sources
WINKEY_DIR = winkey
WINKEY_SRC = $(WINKEY_DIR)\src\Winkey.cpp $(WINKEY_DIR)\src\Hook.cpp $(WINKEY_DIR)\src\Log.cpp
WINKEY_OBJS = $(WINKEY_DIR)\Winkey.obj $(WINKEY_DIR)\Hook.obj $(WINKEY_DIR)\Log.obj
WINKEY_EXE = winkey.exe

# Default target: build everything
all: tinky winkey

# ----------------------------
# Build Tinky
tinky: $(TINKY_EXES)

# Link svc.exe
svc.exe: $(TINKY_DIR)\src\svc.obj $(TINKY_DIR)\src\ServiceManager.obj $(TINKY_DIR)\src\ServiceRuntime.obj $(TINKY_DIR)\src\Utils.obj
	link /nologo /SUBSYSTEM:CONSOLE $** Advapi32.lib /OUT:$@

# Link svc_updater.exe
svc_updater.exe: $(TINKY_DIR)\src\svc_updater.obj
	link /nologo /SUBSYSTEM:CONSOLE $** Advapi32.lib /OUT:$@

# Compile step
.cpp.obj:
	$(CXX) $(CXXFLAGS) /c $< /Fo$@

# ----------------------------
# Build Winkey
winkey: $(WINKEY_EXE)

$(WINKEY_EXE): $(WINKEY_OBJS)
	$(CXX) $(CXXFLAGS) $** user32.lib /Fe$@

# Explicit compile rules
$(WINKEY_OBJS): $(WINKEY_SRC)
	@for %F in ($**) do $(CXX) $(CXXFLAGS) /c %F /Fo$(WINKEY_DIR)\%~nF.obj

# ----------------------------
# Clean Tinky build files
clean_tinky:
	del /Q $(TINKY_DIR)\src\*.obj $(TINKY_EXES) 2>NUL

# Clean Winkey build files
clean_winkey:
	del /Q $(WINKEY_DIR)\*.obj $(WINKEY_EXE) 2>NUL

# Clean everything
clean: clean_tinky clean_winkey clogs

# Remove all .log files
clogs:
	del /Q *.log 2>NUL

# Rebuild everything
re: clean all
