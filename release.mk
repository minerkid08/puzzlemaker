baseFiles := $(shell find packages/base -type f | sed 's/ /\\ /g')
logicFiles := $(shell find packages/logic -type f | sed 's/ /\\ /g')
shaders := $(shell find shaders -type f)
samples := $(shell find maps/samples -type f -name "*.chamb")
editorThemes := $(shell find editorThemes -type f)
docs := $(shell find docs -type f)
images := $(shell find images -type f)

linux := build/linux/puzzlemaker
linuxShaders := $(patsubst shaders/%, build/linux/puzzlemaker/shaders/%, $(shaders))
linuxSamples := $(patsubst maps/samples/%, build/linux/puzzlemaker/maps/samples/%, $(samples))
linuxEditorThemes := $(patsubst editorThemes/%, build/linux/puzzlemaker/editorThemes/%, $(editorThemes))
linuxDocs := $(patsubst docs/%, build/linux/puzzlemaker/docs/%, $(docs))
linuxImages := $(patsubst images/%, build/linux/puzzlemaker/images/%, $(images))

windows := build/windows/puzzlemaker
windowsShaders := $(patsubst shaders/%, build/windows/puzzlemaker/shaders/%, $(shaders))
windowsSamples := $(patsubst maps/samples/%, build/windows/puzzlemaker/maps/samples/%, $(samples))
windowsEditorThemes := $(patsubst editorThemes/%, build/windows/puzzlemaker/editorThemes/%, $(editorThemes))
windowsDocs := $(patsubst docs/%, build/windows/puzzlemaker/docs/%, $(docs))
windowsImages := $(patsubst images/%, build/windows/puzzlemaker/images/%, $(images))

all: build/puzzlemaker-windows.zip build/puzzlemaker-linux.zip

build/base.zip: $(baseFiles)
	@echo zipping base.zip
	@mkdir -p $(@D)
	@cd packages/base && zip -r base.zip * >> /dev/null
	@mv packages/base/base.zip build

build/logic.zip: $(logicFiles)
	@echo zipping logic.zip
	@mkdir -p $(@D)
	@cd packages/logic && zip -r logic.zip * >> /dev/null
	@mv packages/logic/logic.zip build

$(linux)/shaders/%: shaders/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@
$(linux)/docs/%: docs/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@
$(linux)/images/%: images/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@
$(linux)/editorThemes/%: editorThemes/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@
$(linux)/maps/samples/%: maps/samples/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(linux)/compileSteps.json: compileSteps.json.linux
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(linux)/imgui.ini: imgui.ini.template
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(linux)/puzzlemaker: build/linux/puzzlemaker.bin
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(linux)/packages/base.zip: build/base.zip
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(linux)/packages/logic.zip: build/logic.zip
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(linux)/%: %
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

build/puzzlemaker-linux.zip: $(linuxShaders) $(linux)/compileSteps.json $(linux)/imgui.ini $(linux)/puzzlemaker $(linux)/LexendDeca.ttf $(linuxEditorThemes) $(linuxDocs) $(linuxImages) $(linuxSamples) $(linux)/README.md $(linux)/icons.png $(linux)/packages/base.zip $(linux)/packages/logic.zip $(linux)/libglfw.so $(linux)/libzip.so
	@echo zipping puzzlemaker-linux.zip
	@cd build/linux && zip -r ../puzzlemaker-linux.zip puzzlemaker >> /dev/null

$(windows)/shaders/%: shaders/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@
$(windows)/docs/%: docs/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@
$(windows)/images/%: images/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@
$(windows)/editorThemes/%: editorThemes/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@
$(windows)/maps/samples/%: maps/samples/%
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(windows)/compileSteps.json: compileSteps.json.windows
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(windows)/imgui.ini: imgui.ini.template
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(windows)/puzzlemaker.exe: build/windows/puzzlemaker.exe
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(windows)/puzzlemaker.pdb: build/windows/puzzlemaker.pdb
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(windows)/packages/base.zip: build/base.zip
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(windows)/packages/logic.zip: build/logic.zip
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

$(windows)/%: %
	@echo copying $@
	@mkdir -p $(@D)
	@cp $< $@

build/puzzlemaker-windows.zip: $(windowsShaders) $(windows)/compileSteps.json $(windows)/imgui.ini $(windows)/puzzlemaker.exe $(windows)/puzzlemaker.pdb $(windows)/LexendDeca.ttf $(windowsEditorThemes) $(windowsDocs) $(windowsImages) $(windowsSamples) $(windows)/README.md $(windows)/icons.png $(windows)/packages/base.zip $(windows)/packages/logic.zip $(windows)/busybox.exe $(windows)/mkdir.exe $(windows)/cp.exe $(windows)/libz.dll $(windows)/libzip.dll $(windows)/glfw3.dll
	@echo zipping puzzlemaker-windows.zip
	@cd build/windows && zip -r ../puzzlemaker-windows.zip puzzlemaker >> /dev/null
