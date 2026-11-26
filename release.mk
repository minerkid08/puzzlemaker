baseFiles := $(shell find packages/base -type f | sed 's/ /\\ /g')
logicFiles := $(shell find packages/logic -type f | sed 's/ /\\ /g')
shaders := $(shell find shaders -type f)
samples := $(shell find maps/samples -type f -name "*.chamb")
editorThemes := $(shell find editorThemes -type f)
docs := $(shell find docs -type f)
images := $(shell find images -type f)

linuxShaders := $(patsubst shaders/%, build/linux/puzzlemaker/shaders/%, $(shaders))
linuxSamples := $(patsubst maps/samples/%, build/linux/puzzlemaker/maps/samples/%, $(samples))
linuxEditorThemes := $(patsubst editorThemes/%, build/linux/puzzlemaker/editorThemes/%, $(editorThemes))
linuxDocs := $(patsubst docs/%, build/linux/puzzlemaker/docs/%, $(docs))
linuxImages := $(patsubst images/%, build/linux/puzzlemaker/images/%, $(images))

windowsShaders := $(patsubst shaders/%, build/windows/puzzlemaker/shaders/%, $(shaders))
windowsSamples := $(patsubst maps/samples/%, build/windows/puzzlemaker/maps/samples/%, $(samples))
windowsEditorThemes := $(patsubst editorThemes/%, build/windows/puzzlemaker/editorThemes/%, $(editorThemes))
windowsDocs := $(patsubst docs/%, build/windows/puzzlemaker/docs/%, $(docs))
windowsImages := $(patsubst images/%, build/windows/puzzlemaker/images/%, $(images))

all: build/puzzlemaker-windows.zip build/puzzlemaker-linux.zip

build/base.zip: $(baseFiles)
	mkdir -p build
	cd packages/base && zip -r base.zip *
	mv packages/base/base.zip build

build/logic.zip: $(logicFiles)
	mkdir -p build
	cd packages/logic && zip -r logic.zip *
	mv packages/logic/logic.zip build

build/linux/puzzlemaker/shaders/%: shaders/%
	cp $< $@
build/linux/puzzlemaker/docs/%: docs/%
	cp $< $@
build/linux/puzzlemaker/images/%: images/%
	cp $< $@
build/linux/puzzlemaker/editorThemes/%: editorThemes/%
	cp $< $@
build/linux/puzzlemaker/maps/samples/%: maps/samples/%
	cp $< $@

build/linux: build/base.zip build/logic.zip
	mkdir -p build/linux/puzzlemaker/packages
	mkdir -p build/linux/puzzlemaker/shaders
	mkdir -p build/linux/puzzlemaker/maps/samples
	mkdir -p build/linux/puzzlemaker/editorThemes
	mkdir -p build/linux/puzzlemaker/docs
	mkdir -p build/linux/puzzlemaker/images

build/puzzlemaker-linux.zip: build/linux $(linuxShaders) compileSteps.json.linux imgui.ini.template puzzlemaker/bin/puzzlemaker LexendDeca.ttf $(linuxEditorThemes) $(linuxDocs) $(linuxImages) $(linuxSamples) README.md icons.png
	cp build/base.zip build/linux/puzzlemaker/packages/base.zip
	cp build/logic.zip build/linux/puzzlemaker/packages/logic.zip
	cp compileSteps.json.linux build/linux/puzzlemaker/compileSteps.json
	cp imgui.ini.template build/linux/puzzlemaker/imgui.ini
	cp puzzlemaker/bin/puzzlemaker build/linux/puzzlemaker/puzzlemaker
	cp LexendDeca.ttf build/linux/puzzlemaker/LexendDeca.ttf
	cp README.md build/linux/puzzlemaker/README.md
	cp icons.png build/linux/puzzlemaker/icons.png
	cd build/linux && zip -r ../puzzlemaker-linux.zip *

build/windows/puzzlemaker/shaders/%: shaders/%
	cp $< $@
build/windows/puzzlemaker/docs/%: docs/%
	cp $< $@
build/windows/puzzlemaker/images/%: images/%
	cp $< $@
build/windows/puzzlemaker/editorThemes/%: editorThemes/%
	cp $< $@
build/windows/puzzlemaker/maps/samples/%: maps/samples/%
	cp $< $@

build/windows: build/base.zip build/logic.zip
	mkdir -p build/windows/puzzlemaker/packages
	mkdir -p build/windows/puzzlemaker/shaders
	mkdir -p build/windows/puzzlemaker/maps/samples
	mkdir -p build/windows/puzzlemaker/editorThemes
	mkdir -p build/windows/puzzlemaker/docs
	mkdir -p build/windows/puzzlemaker/images

build/puzzlemaker-windows.zip: build/windows $(windowsShaders) compileSteps.json.windows imgui.ini.template LexendDeca.ttf $(windowsEditorThemes) $(windowsDocs) $(windowsImages) $(windowsSamples) README.md icons.png build/puzzlemaker.exe build/puzzlemaker.pdb busybox.exe mkdir.exe cp.exe glfw3.dll libz.dll libzip.dll
	cp build/base.zip build/windows/puzzlemaker/packages/base.zip
	cp build/logic.zip build/windows/puzzlemaker/packages/logic.zip
	cp compileSteps.json.windows build/windows/puzzlemaker/compileSteps.json
	cp imgui.ini.template build/windows/puzzlemaker/imgui.ini
	cp build/puzzlemaker.exe build/windows/puzzlemaker/puzzlemaker.exe
	cp build/puzzlemaker.pdb build/windows/puzzlemaker/puzzlemaker.pdb
	cp LexendDeca.ttf build/windows/puzzlemaker/LexendDeca.ttf
	cp README.md build/windows/puzzlemaker/README.md
	cp busybox.exe build/windows/puzzlemaker/busybox.exe
	cp cp.exe build/windows/puzzlemaker/cp.exe
	cp mkdir.exe build/windows/puzzlemaker/dir.exe
	cp glfw3.dll build/windows/puzzlemaker/glfw3.dll
	cp libz.dll build/windows/puzzlemaker/libz.dll
	cp libzip.dll build/windows/puzzlemaker/libzip.dll
	cd build/windows && zip -r ../puzzlemaker-windows.zip *
