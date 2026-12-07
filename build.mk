src := puzzlemaker/src
libDir := ../libs
puzBuild := $(build)/puz

inc := -Ipuzzlemaker/src \
			-I../libs/libzip \
			-I../libs/lua/export/lua \
			-I../libs/lua/export \
			-I../libs/cglm/src \
			-I../libs/glad/src \
			-I../libs/clib/src \
			-I../libs/cjson/src \
			-I../libs/stb \
			-I../libs/cimgui/src \
			-I../libs/glfw/export

srcFiles = $(shell find $(src) -name "*.c")
luaFiles = $(shell find $(libDir)/lua/src -name "*.c")
gladFiles = $(shell find $(libDir)/glad/src/glad -name "*.c")
cjsonFiles = $(shell find $(libDir)/cjson/src -name "*.c")
clibFiles = $(shell find $(libDir)/clib/src -name "*.c")

objFiles = $(patsubst $(src)/%.c, $(puzBuild)/%.o, $(srcFiles))
luaObjFiles = $(patsubst $(libDir)/%.c, $(build)/%.o, $(luaFiles))
gladObjFiles = $(patsubst $(libDir)/%.c, $(build)/%.o, $(gladFiles))
cjsonObjFiles = $(patsubst $(libDir)/%.c, $(build)/%.o, $(cjsonFiles))
clibObjFiles = $(patsubst $(libDir)/%.c, $(build)/%.o, $(clibFiles))

dFiles = $(patsubst $(src)/%.c, $(puzBuild)/%.d, $(srcFiles))
luaDFiles = $(patsubst $(libDir)/%.c, $(build)/%.d, $(luaFiles))
gladDFiles = $(patsubst $(libDir)/%.c, $(build)/%.d, $(gladFiles))
cjsonDFiles = $(patsubst $(libDir)/%.c, $(build)/%.d, $(cjsonFiles))
clibDFiles = $(patsubst $(libDir)/%.c, $(build)/%.d, $(clibFiles))

windows: CC = clang
windows: CARG = --target=x86_64-windows-msvc
windows: $(build)/lua.lib $(build)/glad.lib $(build)/cjson.lib $(build)/clib.lib $(objFiles)
	@$(CC) $(CARG) -fuse-ld=lld -g $^ $(libDir)/cimgui/cimgui.lib $(libDir)/glfw/glfw3.lib $(libDir)/libzip/libzip.lib -ldbghelp -o build/windows/puzzlemaker.exe

linux: CC = gcc
linux: $(luaObjFiles) $(gladObjFiles) $(cjsonObjFiles) $(clibObjFiles) $(objFiles)
	$(CC) -g $^ $(libDir)/cimgui/bin/cimgui.a -lm -lstdc++ -L. -lglfw -lzip -o build/linux/puzzlemaker.bin

$(build)/lua.lib: $(luaObjFiles)
	@echo linking $@
	@ar rcs $@ $^
$(build)/glad.lib: $(gladObjFiles)
	@echo linking $@
	@ar rcs $@ $^
$(build)/cjson.lib: $(cjsonObjFiles)
	@echo linking $@
	@ar rcs $@ $^
$(build)/clib.lib: $(clibObjFiles)
	@echo linking $@
	@ar rcs $@ $^

$(build)/lua.a: $(luaObjFiles)
	@echo linking $@
	@ar rcs $@ $^
$(build)/glad.a: $(gladObjFiles)
	@echo linking $@
	@ar rcs $@ $^
$(build)/cjson.a: $(cjsonObjFiles)
	@echo linking $@
	@ar rcs $@ $^
$(build)/clib.a: $(clibObjFiles)
	@echo linking $@
	@ar rcs $@ $^

$(puzBuild)/%.o: $(src)/%.c
	@echo building $<
	@mkdir -p $(@D)
	@$(CC) $(CARG) $(inc) -g -c $< -o $@ -Wno-deprecated-declarations -MMD -MP

$(build)/%.o: $(libDir)/%.c
	@echo building $<
	@mkdir -p $(@D)
	@$(CC) $(CARG) $(inc) -g -c $< -o $@ -Wno-deprecated-declarations -MMD -MP

-include $(dFiles) $(luaDFiles) $(gladDFiles) $(cjsonDFiles) $(libDFiles)
